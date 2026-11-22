#!/usr/bin/env python3
"""The C toolchain's corpus and its harness (11/22/26, the C toolchain, track rt).

    tests/cc/run.py --tools DIR --mode linux    build every test with the tools in DIR, link it against libsurf on
                                                the Linux shim (tests/cc/linuxrt/), run it here
    tests/cc/run.py --tools DIR --mode surfos   build it against the real libsurf, put the programs in a copy of
                                                the initrd, boot SurfOS in QEMU and run them there
    tests/cc/run.py --oracle check              build every test with gcc -m32 against the host's own C library and
                                                see that its output is still what the corpus keeps
    tests/cc/run.py --oracle write              keep that output: tests/cc/corpus/NAME.expected (after a new test)
    ... [NAME...]                               only these tests

The corpus is tests/cc/corpus/: a test is NAME.c, or a folder NAME/ whose .c files are compiled one by one and
linked together, and NAME.expected, which is what the program writes to standard output and then a line
"[status N]" with its exit status. A test prints what it worked out and nothing that depends on where it runs.
The expected output is made once, by GCC and glibc in the build's Docker container (--oracle write), and kept, so
that what a test is held to never comes from the toolchain under test or from libsurf.

DIR holds the four stages as programs, called as the toolchain's brief gives them:

    DIR/cpp -I user/include [-I the test's folder] -o NAME.i NAME.c
    DIR/cc1 -o NAME.s NAME.i
    DIR/as  -o NAME.o NAME.s
    DIR/ld  -o NAME --gc-sections crt0.o NAME.o... libsurf.a libcc.a

tests/cc/gnu/ is such a folder with GNU's tools behind the four names; build/O<level>/host/tc/ is where the
toolchain's own are built. crt0.o, libsurf.a and libcc.a come from --lib: by default the Linux shim's folder
(build/O<level>/host/tc/linuxrt) or the real ones (build/O<level>/user/lib), which the Makefile builds.

linux mode needs a host that runs i386 Linux programs; anywhere else (the Mac) it says so and is skipped, with
status 0. surfos mode needs the kernel and the images (make all images) and QEMU, and takes a boot.

The exit status is 0 when every test passed (or the run was skipped), 1 when one failed, 2 for a mistake in the
command or a missing file.
"""
import argparse
import os
import platform
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
CORPUS = HERE / 'corpus'
STATUS = re.compile(rb'\[status (\d+)\]\n\Z')
NAME = re.compile(r'^[a-z][a-z0-9_]*$')
# the oracle: GCC for the same machine the toolchain writes for (the i486 and its x87), against glibc
ORACLE = ['gcc', '-m32', '-std=gnu99', '-O0', '-march=i486', '-mfpmath=387', '-fexcess-precision=standard', '-fno-pie',
          '-no-pie', '-w']


class Failure(Exception):
    def __init__(self, stage, text):
        super().__init__(f'{stage}: {text}')
        self.stage, self.text = stage, text


class Test:
    def __init__(self, name):
        self.name = name
        single, folder = CORPUS / (name + '.c'), CORPUS / name
        if single.is_file():
            self.sources, self.folder = [single], None
        elif folder.is_dir():
            self.sources, self.folder = sorted(folder.glob('*.c')), folder
        else:
            self.sources, self.folder = [], None
        self.expected = CORPUS / (name + '.expected')

    def wanted(self):
        """(standard output, exit status) as the corpus keeps them"""
        if not self.expected.is_file():
            raise Failure('corpus', f'no {self.expected.name} (run.py --oracle write {self.name}, in Docker)')
        data = self.expected.read_bytes()
        m = STATUS.search(data)
        if not m:
            raise Failure('corpus', f'{self.expected.name} does not end with a [status N] line')
        return data[:m.start()], int(m.group(1))


def all_tests():
    names = {p.stem for p in CORPUS.glob('*.c')} | {p.name for p in CORPUS.iterdir() if p.is_dir()}
    return sorted(names)


def tool(stage, cmd, cwd=None, timeout=120):
    """run one step of a build; its output is the message when it fails"""
    try:
        r = subprocess.run([str(c) for c in cmd], cwd=cwd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, timeout=timeout)
    except subprocess.TimeoutExpired:
        raise Failure(stage, f'no end after {timeout} s')
    except OSError as e:
        raise Failure(stage, f'{cmd[0]}: {e.strerror}')
    if r.returncode:
        lines = r.stdout.decode('utf-8', 'replace').strip().splitlines()
        more = [f'... and {len(lines) - 12} more lines'] if len(lines) > 12 else []
        raise Failure(stage, '\n    '.join([f'status {r.returncode}'] + lines[:12] + more))


def build(test, tools, lib, include, work):
    """the four stages, each source by itself and then the link; the program's path"""
    out = work / test.name
    shutil.rmtree(out, ignore_errors=True)              # nothing of an earlier build is taken for this one's
    out.mkdir(parents=True)
    objects = []
    for src in test.sources:
        base = out / src.stem
        dirs = ['-I', include] + (['-I', test.folder] if test.folder else [])
        tool('cpp', [tools / 'cpp'] + dirs + ['-o', base.with_suffix('.i'), src])
        tool('cc1', [tools / 'cc1', '-o', base.with_suffix('.s'), base.with_suffix('.i')])
        tool('as', [tools / 'as', '-o', base.with_suffix('.o'), base.with_suffix('.s')])
        objects.append(base.with_suffix('.o'))
    exe = out / 'program'
    tool('ld', [tools / 'ld', '-o', exe, '--gc-sections', lib / 'crt0.o'] + objects + [lib / 'libsurf.a', lib / 'libcc.a'])
    return exe


def run_here(exe, rundir, timeout=60):
    """a program run on this host, in a folder of its own: (standard output, status)"""
    shutil.rmtree(rundir, ignore_errors=True)
    rundir.mkdir(parents=True)
    try:
        r = subprocess.run([str(exe)], cwd=rundir, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, timeout=timeout)
    except subprocess.TimeoutExpired:
        raise Failure('run', f'no end after {timeout} s')
    except OSError as e:
        raise Failure('run', e.strerror)
    finally:
        shutil.rmtree(rundir, ignore_errors=True)
    if r.returncode < 0:
        err = r.stderr.decode('utf-8', 'replace').strip()
        raise Failure('run', f'ended by signal {-r.returncode}' + (f'\n    {err}' if err else ''))
    return r.stdout, r.returncode


def compare(got, status, want, want_status):
    """a Failure that shows the first line that differs"""
    if got != want:
        a, b = got.split(b'\n'), want.split(b'\n')
        n = next((i for i in range(min(len(a), len(b))) if a[i] != b[i]), min(len(a), len(b)))
        show = lambda lines: repr(lines[n].decode('utf-8', 'replace')) if n < len(lines) else 'nothing (it ends before)'
        raise Failure('output', f'line {n + 1} is {show(a)}\n    the corpus has {show(b)}')
    if status != want_status:
        raise Failure('status', f'{status}, the corpus has {want_status}')


def can_run_i386():
    return platform.system() == 'Linux' and platform.machine() in ('x86_64', 'i386', 'i486', 'i586', 'i686', 'amd64')


def report(results, what):
    failed = [(n, e) for n, e in results if e]
    for name, e in failed:
        print(f'FAIL {name}: {e}')
    print(f'tests/cc: {len(results)} tests, {len(results) - len(failed)} passed, {len(failed)} failed ({what})')
    return 1 if failed else 0


# ---- the oracle: GCC and the host's C library ----------------------------------------------------------------

def oracle(tests, write, work, verbose):
    results = []
    for t in tests:
        try:
            exe = work / (t.name + '.oracle')
            tool('gcc', ORACLE + (['-I', t.folder] if t.folder else []) + ['-o', exe] + t.sources + ['-lm'])
            out, status = run_here(exe, work / 'run')
            if write:
                t.expected.write_bytes(out + b'[status %d]\n' % status)
            else:
                compare(out, status, *t.wanted())
            results.append((t.name, None))
            if verbose:
                print(f'PASS {t.name}')
        except Failure as e:
            results.append((t.name, e))
    return report(results, 'the oracle: gcc -m32 and the host\'s C library' + (', written' if write else ''))


# ---- linux mode ----------------------------------------------------------------------------------------------

def linux(tests, tools, lib, include, work, verbose):
    results = []
    for t in tests:
        try:
            want = t.wanted()
            exe = build(t, tools, lib, include, work)
            compare(*run_here(exe, work / 'run'), *want)
            results.append((t.name, None))
            if verbose:
                print(f'PASS {t.name}')
        except Failure as e:
            results.append((t.name, e))
    return report(results, f'linux, tools {tools}')


# ---- surfos mode ---------------------------------------------------------------------------------------------

def surfos(tests, tools, lib, include, work, verbose, a):
    """Every program and its expected output go into /initrd/cctest of a copy of the initrd. SurfOS runs each with
    its output in a file on the test disk and compares the two itself (cmp), so nothing of a program's output
    has to survive the serial console; what comes back is two marks a test, with the statuses in them. The marks
    are written by echo with $? in them, so the command's own echo on the console is never taken for one."""
    results, built = [], []
    for t in tests:
        try:
            want = t.wanted()
            built.append((t, build(t, tools, lib, include, work), want))
        except Failure as e:
            results.append((t.name, e))
    if built:
        for f in (a.kernel, a.initrd, a.disk):
            if not Path(f).is_file():
                print(f'run.py: {f} is not there (make all images)', file=sys.stderr)
                return 2
        initrd = work / 'initrd-cctest.tar'
        shutil.copyfile(a.initrd, initrd)
        with tarfile.open(initrd, 'a', format=tarfile.USTAR_FORMAT) as tar:
            folder = tarfile.TarInfo('cctest')
            folder.type, folder.mode = tarfile.DIRTYPE, 0o755
            tar.addfile(folder)
            for t, exe, (out, _) in built:
                tar.add(exe, arcname=f'cctest/{t.name}')
                exp = work / t.name / 'expected-output'
                exp.write_bytes(out)
                tar.add(exp, arcname=f'cctest/{t.name}.exp')
        commands = ['cd /hda1']
        for t, _, _ in built:
            commands.append(f'/initrd/cctest/{t.name} > CCT.OUT; echo "cct-run-{t.name}=$?"')
            commands.append(f'cmp CCT.OUT /initrd/cctest/{t.name}.exp; echo "cct-cmp-{t.name}=$?"')
        commands.append('rm -f CCT.OUT')
        cmd = [sys.executable, str(REPO / 'tools' / 'qemu-run.py'), '--qemu', a.qemu, '--kernel', a.kernel, '--mem', '256',
               '--disk', a.disk, '--initrd', str(initrd), '--no-net', '--shell'] + commands
        try:
            r = subprocess.run(cmd, cwd=REPO, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                               timeout=120 + 30 * len(commands))
            text = r.stdout.decode('utf-8', 'replace')
        except subprocess.TimeoutExpired as e:
            text = (e.stdout or b'').decode('utf-8', 'replace') + '\n(QEMU did not end)'
        os.remove(initrd)
        for t, _, (_, want_status) in built:
            ran = re.search(rf'cct-run-{t.name}=(\d+)', text)
            same = re.search(rf'cct-cmp-{t.name}=(\d+)', text)
            if not ran or not same:
                results.append((t.name, Failure('run', 'SurfOS never said how it ended (the transcript is below)')))
            elif int(ran.group(1)) != want_status:
                results.append((t.name, Failure('status', f'{ran.group(1)}, the corpus has {want_status}')))
            elif int(same.group(1)) != 0:
                results.append((t.name, Failure('output', 'it is not what the corpus has (cmp on SurfOS, in the transcript)')))
            else:
                results.append((t.name, None))
                if verbose:
                    print(f'PASS {t.name}')
        if verbose or any(e and e.stage in ('run', 'output') for _, e in results):
            print('---- the serial console ----\n' + text[-6000:])
    results.sort(key=lambda r: r[0])
    return report(results, f'surfos, tools {tools}')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--tools', help='the folder with cpp, cc1, as and ld')
    ap.add_argument('--mode', choices=('linux', 'surfos'))
    ap.add_argument('--oracle', choices=('check', 'write'))
    ap.add_argument('--build', default='build/O0', help='the build folder (default build/O0)')
    ap.add_argument('--lib', help='the folder with crt0.o, libsurf.a and libcc.a')
    ap.add_argument('--include', default=str(REPO / 'user' / 'include'), help='the headers (default user/include)')
    ap.add_argument('--work', help='where the programs are built (default BUILD/host/tc/corpus-MODE)')
    ap.add_argument('--kernel', help='surfos mode: the kernel (default BUILD/surfos.bin)')
    ap.add_argument('--initrd', default='build/images/initrd.tar', help='surfos mode: the initrd to add the programs to')
    ap.add_argument('--disk', default='build/images/test.img', help='surfos mode: the disk the programs write to')
    ap.add_argument('--qemu', default='qemu-system-i386')
    ap.add_argument('-v', '--verbose', action='store_true', help='say every test that passes')
    ap.add_argument('names', nargs='*', metavar='NAME')
    a = ap.parse_args()
    if bool(a.oracle) == bool(a.mode) or (a.mode and not a.tools):
        ap.error('give --tools DIR --mode linux|surfos, or --oracle check|write')

    names = a.names or all_tests()
    for n in names:
        if not NAME.match(n) or not Test(n).sources:
            print(f'run.py: no test {n} in {CORPUS}', file=sys.stderr)
            return 2
    tests = [Test(n) for n in names]
    build_dir = Path(a.build)
    what = a.mode or 'oracle'
    work = Path(a.work) if a.work else build_dir / 'host' / 'tc' / f'corpus-{what}'

    if what in ('linux', 'oracle') and not can_run_i386():
        print(f'tests/cc: skipped ({what}): this host ({platform.system()} {platform.machine()}) cannot run i386 Linux '
              'programs; run it in Docker (devenv/build.sh unittest)')
        return 0

    work.mkdir(parents=True, exist_ok=True)
    work = work.resolve()
    if a.oracle:
        return oracle(tests, a.oracle == 'write', work, a.verbose)

    tools = Path(a.tools).resolve()
    lib = Path(a.lib).resolve() if a.lib else (build_dir / ('host/tc/linuxrt' if a.mode == 'linux' else 'user/lib')).resolve()
    missing = [str(p) for p in [tools / s for s in ('cpp', 'cc1', 'as', 'ld')] +
               [lib / f for f in ('crt0.o', 'libsurf.a', 'libcc.a')] if not p.is_file()]
    if missing:
        print('run.py: not there: ' + ', '.join(missing), file=sys.stderr)
        return 2
    include = Path(a.include).resolve()
    if a.mode == 'linux':
        return linux(tests, tools, lib, include, work, a.verbose)
    a.kernel = a.kernel or str(build_dir / 'surfos.bin')
    return surfos(tests, tools, lib, include, work, a.verbose, a)


if __name__ == '__main__':
    sys.exit(main())
