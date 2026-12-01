#!/usr/bin/env python3
"""The corpus of tests/cc through cc in one go (11/22/26, the C toolchain, track driver).

    tests/host/driver/corpus.py --cc build/O0/host/tc/cc [--build build/O0] [--known FILE] [-v] [NAME...]

tests/cc/run.py builds a test a stage at a time, four programs a source. This builds each with one command, as a
person on SurfOS does:

    cc -I user/include [-I the test's folder] NAME.c... -o program

which is the four stages in one process, each one's output the next one's input in memory, then links against
libsurf on the Linux shim (crt0.o, libsurf.a and libcc.a of BUILD/host/tc/linuxrt, through SURFCC_LIB), runs the
program and holds its output and status to the corpus's NAME.expected. What a test is, how it is run and how it is
compared are run.py's own (its Test, run_here and compare are used as they are). A file x.gcc.c is compiled by GCC
first (tests/cc/gnu's cpp, cc1 and as) and handed to cc as an object: the toolchain's code meeting GCC's.

11/30/26 (the review): each test is then built a second time as a makefile builds it, in two steps and in a
folder of its own,

    cc -c [-I the test's folder] NAME.c...          (the headers found through SURFCC_INCLUDE alone, no -I for them)
    cc NAME.o... -o program

and that program must be the same bytes as the first and is run and held to the corpus too. And cc's own status is
held where a build must fail: 1 for an error in a source and for a link that lacks a function, 2 for a file that
is not there, with no program written each time.

--known FILE names tests that are known to fail for a fault in a stage (a name a line, the reason after a #). Such
a test that fails is said as KNOWN and does not fail the run; one that passes is said too, so that the list
shrinks when the stage is mended. Without --known every failure counts.

It needs a host that runs i386 Linux programs; anywhere else it says so and is skipped, with status 0. Status 0
when nothing failed that is not known, 1 otherwise, 2 for a missing file.
"""
import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(REPO / 'tests' / 'cc'))
import run as harness                                   # noqa: E402  (tests/cc/run.py)


def known_list(path):
    known = {}
    for line in Path(path).read_text(encoding='utf-8').splitlines():
        name, _, why = line.partition('#')
        if name.strip():
            known[name.strip()] = why.strip()
    return known


def build(t, cc, include, work):
    """the program's path: GCC's files into objects first, then everything through one cc"""
    if t.for_gcc and not harness.have_gcc():
        raise harness.Skip('it has a file for GCC, and there is no GCC for the i386 here')
    out = work / t.name
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    dirs = ['-I', include] + (['-I', t.folder] if t.folder else [])
    files = []
    for src in t.sources:
        if src not in t.for_gcc:
            files.append(src)
            continue
        base = out / src.name[:-2]
        harness.tool('gcc: cpp', [harness.GNU / 'cpp'] + dirs + ['-o', str(base) + '.i', src])
        harness.tool('gcc: cc1', [harness.GNU / 'cc1', '-o', str(base) + '.s', str(base) + '.i'])
        harness.tool('gcc: as', [harness.GNU / 'as', '-o', str(base) + '.o', str(base) + '.s'])
        files.append(str(base) + '.o')
    exe = out / 'program'
    harness.tool('cc', [cc] + dirs + files + ['-o', exe])
    return exe


def build_in_steps(t, cc, work, first):
    """the program built again in two steps, objects first: its path. first is the build() of the same test,
    whose GCC objects are used as they are"""
    out = work / (t.name + '.steps')
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    dirs = ['-I', t.folder] if t.folder else []
    mine = [src for src in t.sources if src not in t.for_gcc]
    harness.tool('cc -c', [cc, '-c'] + dirs + mine, cwd=out)
    objects = [str(first.parent / (src.name[:-2] + '.o')) if src in t.for_gcc else src.name[:-2] + '.o' for src in t.sources]
    missing = [o for o in objects if not (out / o).is_file()]
    if missing:
        raise harness.Failure('cc -c', 'status 0 and no ' + ', '.join(missing))
    harness.tool('cc (objects)', [cc] + objects + ['-o', 'program'], cwd=out)
    return out / 'program'


def statuses(cc, work):
    """cc's own status where a build must fail, against the real libraries: a line for each that is wrong"""
    out = work / 'statuses'
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    (out / 'bad.c').write_text('#include <stdio.h>\nint main(void) {\n    return nothing;\n}\n')
    (out / 'undef.c').write_text('int nowhere(void);\nint main(void) { return nowhere(); }\n')
    (out / 'good.c').write_text('#include <stdio.h>\nint main(void) { puts("good"); return 0; }\n')
    wrong = []
    for args, status, said in ((['bad.c', '-o', 'p'], 1, 'bad.c:3: error: '), (['undef.c', '-o', 'p'], 1, "undefined reference to 'nowhere'"),
                               (['good.c', 'bad.c', '-o', 'p'], 1, 'bad.c:3: error: '), (['nothere.c', '-o', 'p'], 2, 'cc: nothere.c: '),
                               (['good.c', '-lnothere', '-o', 'p'], 2, 'cc: -lnothere: '), (['good.c', '-o', 'p'], 0, '')):
        r = subprocess.run([str(cc)] + args, cwd=out, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                           timeout=120)
        err = r.stderr.decode('utf-8', 'replace')
        if r.returncode != status or said not in err or (status == 0 and err) or (out / 'p').is_file() != (status == 0):
            wrong.append(f"cc {' '.join(args)}: status {r.returncode}, wanted {status}"
                         f"{'' if (out / 'p').is_file() == (status == 0) else ', and the program is ' + ('there' if status else 'not there')}"
                         f": {err.strip()[:200]}")
    return wrong


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--cc', required=True, help='the cc under test (build/O<level>/host/tc/cc)')
    ap.add_argument('--build', default='build/O0', help='the build folder (default build/O0)')
    ap.add_argument('--lib', help='the folder with crt0.o, libsurf.a and libcc.a (default BUILD/host/tc/linuxrt)')
    ap.add_argument('--include', default=str(REPO / 'user' / 'include'), help='the headers (default user/include)')
    ap.add_argument('--known', help='the tests known to fail, a name a line')
    ap.add_argument('-v', '--verbose', action='store_true', help='say every test that passes')
    ap.add_argument('names', nargs='*', metavar='NAME')
    a = ap.parse_args()

    if not harness.can_run_i386():
        print('tests/host/driver/corpus.py: skipped: this host cannot run i386 Linux programs; run it in Docker '
              '(devenv/build.sh unittest)')
        return 0
    names = a.names or harness.all_tests()
    tests = [harness.Test(n) for n in names]
    for t in tests:
        if not t.sources:
            print(f'corpus.py: no test {t.name} in {harness.CORPUS}', file=sys.stderr)
            return 2
    cc = Path(a.cc).resolve()
    build_dir = Path(a.build)
    lib = Path(a.lib).resolve() if a.lib else (build_dir / 'host/tc/linuxrt').resolve()
    include = Path(a.include).resolve()
    missing = [str(p) for p in [cc] + [lib / f for f in ('crt0.o', 'libsurf.a', 'libcc.a')] if not p.is_file()]
    if missing:
        print('corpus.py: not there: ' + ', '.join(missing), file=sys.stderr)
        return 2
    known = known_list(a.known) if a.known else {}
    work = (build_dir / 'host' / 'tc' / 'corpus-oneshot').resolve()
    work.mkdir(parents=True, exist_ok=True)
    os.environ['SURFCC_LIB'] = str(lib)
    os.environ['SURFCC_INCLUDE'] = str(include)

    passed, failed, were_known, skipped, mended = 0, [], [], 0, []
    for t in tests:
        try:
            want = t.wanted()
            exe = build(t, cc, include, work)
            harness.compare(*harness.run_here(t, exe, work / 'run')[:2], *want)
            again = build_in_steps(t, cc, work, exe)
            if again.read_bytes() != exe.read_bytes():
                raise harness.Failure('cc (objects)', 'the program built in two steps is not the bytes of the one built in one')
            harness.compare(*harness.run_here(t, again, work / 'run')[:2], *want)
            passed += 1
            if t.name in known:
                mended.append(t.name)
            elif a.verbose:
                print(f'PASS {t.name}')
        except harness.Skip as e:
            skipped += 1
            print(f'SKIP {t.name}: {e}')
        except harness.Failure as e:
            if t.name in known:
                were_known.append(t.name)
                print(f'KNOWN {t.name}: {known[t.name]}')
                if a.verbose:
                    print(f'    {e}')
            else:
                failed.append(t.name)
                print(f'FAIL {t.name}: {e}')
    for name in mended:
        print(f'NOW PASSES {name}: take it out of {a.known} ({known[name]})')
    wrong = statuses(cc, work)
    for line in wrong:
        print(f'FAIL statuses: {line}')
    if wrong:
        failed.append('statuses')
    elif a.verbose:
        print('PASS statuses')
    print(f'tests/host/driver/corpus.py: {len(tests)} tests through one cc each and again in two steps, {passed} passed, '
          f'{len(failed)} failed, cc\'s statuses {"wrong" if wrong else "right"}' +
          (f', {len(were_known)} known to fail' if known else '') + (f', {skipped} skipped' if skipped else '') +
          f' (cc {cc})')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
