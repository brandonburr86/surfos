#!/usr/bin/env python3
"""The bootstrap in linux mode (11/30/26, the C toolchain, track rt, stage 2; the survey's first try).

    tests/cc/bootstrap.py --cc BUILD/host/tc/cc --lib BUILD/host/tc/linuxrt --work DIR [--rounds 3] [-v]
                          [--ar BUILD/host/tc/ar --libsurf "sources" --libcc "sources"]

cc as GCC built it (the first) compiles the toolchain's own sources (cpp, cc1, as, ld, the driver, tcbuf, tcfile:
SurfOS's cc, not the host's, so without TC_HOST) into a second cc, linked against libsurf on the Linux shim
(tests/cc/linuxrt), where it runs as it would on SurfOS, under SurfOS's limits. The second compiles the same
sources into a third. The second and the third must be the same bytes: a compiler that compiles itself wrongly,
in any way that changes what it writes, shows here. This says so, object by object when they differ, with how
long each round took, its slowest compile and the most memory a compile had (the whole process as the host counts
it, which under an emulator is mostly the emulator, and from the second on what the program itself asked sbrk()
for: the shim says it with LINUXRT_HEAP). Last, the newest cc builds rootfs/share/cc/hello.c and the program runs.

With --libsurf the libraries of the shim are made first by the first cc, from the sources named (make
unittest names libsurf's and libcc's as the Makefile has them), and every cc is linked against those: then the
second cc has no object of GCC's in it at all, as a program of a make TC=surf tree has none. Each cc must be the
same bytes as the one before it; where two differ, the first object that differs is named, with both files.

It needs a host that runs i386 Linux programs (the devenv's Docker image); elsewhere it says so and is skipped.
A program that SurfOS's cc wrote is made executable here: SurfOS has no permissions, so its cc asks for none, and
the shim's open() gives every new file 0666. Every run is bounded (300 s). The status is 0 when every cc is the
same bytes as the one before and hello ran.
"""
import argparse
import os
import platform
import subprocess
import sys
import time
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent.parent
SECONDS = 300


def sources():
    """the Makefile's TCCC_OBJ, as paths under user/cc (its lists, in its order)"""
    cc = REPO / 'user' / 'cc'
    out = ['driver/main.c', 'driver/driver.c', 'tcbuf.c', 'tcfile.c']
    out += ['cpp/' + n for n in ('lex.c', 'cpp.c', 'direct.c', 'macro.c', 'expr.c')]
    out += sorted('cc1/' + p.name for p in (cc / 'cc1').glob('*.c') if p.name != 'main.c')
    out += sorted('as/' + p.name for p in (cc / 'as').glob('*.c') if p.name != 'main.c')
    out += ['ld/' + n for n in ('link.c', 'output.c', 'elfread.c', 'archive.c')]
    return out


def run(cmd, env):
    """(status, seconds, heap kB or None, what it said)"""
    t0 = time.time()
    p = subprocess.Popen([str(c) for c in cmd], cwd=REPO, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT)
    try:
        said = p.communicate(timeout=SECONDS)[0]
    except subprocess.TimeoutExpired:
        p.kill()
        said = p.communicate()[0] + b'\nno end after %d s\n' % SECONDS
    said = said.decode('utf-8', 'replace')
    heap = None
    lines = []
    for line in said.splitlines():
        if line.startswith('linuxrt: heap ') and line.endswith(' KB'):
            heap = int(line.split()[2])
        else:
            lines.append(line)
    return p.returncode, time.time() - t0, heap, '\n'.join(lines)


def children_rss():
    import resource
    return resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss


def round_(n, cc, out, env, verbose):
    """one round: every source by cc, then the link; the new cc's path, or None with the failure said"""
    out.mkdir(parents=True, exist_ok=True)
    objects, total, slow, big, heap_most = [], 0.0, (0.0, ''), (0, ''), (0, '')
    for src in sources():
        obj = out / (src[:-2].replace('/', '_') + '.o')
        if obj.exists():
            obj.unlink()
        before = children_rss()
        status, secs, heap, said = run([cc, '-Iuser/cc', '-c', 'user/cc/' + src, '-o', obj], env)
        rss = children_rss()                # the largest child so far: a new largest is this one's
        total += secs
        if secs > slow[0]:
            slow = (secs, src)
        if rss > before and rss > big[0]:
            big = (rss, src)
        if heap is not None and heap > heap_most[0]:
            heap_most = (heap, src)
        if verbose:
            print(f'    {src}: {secs:.2f} s' + (f', heap {heap} KB' if heap is not None else ''))
        if status != 0 or not obj.is_file():
            print(f'round {n}: {cc} could not compile user/cc/{src} (status {status}):')
            print('    ' + '\n    '.join(said.strip().splitlines()[-15:]))
            print(f'    the command: SURFCC_INCLUDE={env["SURFCC_INCLUDE"]} SURFCC_LIB={env["SURFCC_LIB"]} {cc} -Iuser/cc -c user/cc/{src} -o {obj}')
            return None
        objects.append(obj)
    new = out / 'cc'
    if new.exists():
        new.unlink()
    status, secs, heap, said = run([cc] + objects + ['-o', new], env)
    if status != 0 or not new.is_file():
        print(f'round {n}: {cc} could not link the new cc (status {status}):')
        print('    ' + '\n    '.join(said.strip().splitlines()[-15:]))
        return None
    new.chmod(0o755)    # SurfOS has no permissions and its cc asks for none: on the shim a new file is 0666
    link_heap = heap
    print(f'round {n} (by {cc}): {len(objects)} files in {total:.1f} s, the link {secs:.1f} s; the slowest compile '
          f'{slow[0]:.2f} s ({slow[1]})' + (f'; the largest process {big[0] // 1024} MB ({big[1]})' if big[1] else '') +
          (f'; the most from sbrk(): a compile {heap_most[0]} KB ({heap_most[1]}), the link {link_heap} KB'
           if heap_most[0] else '') +
          f'; cc is {new.stat().st_size} bytes')
    return new


def own_lib(cc, ar, lib, libsurf, libcc, env):
    """crt0.o, libsurf.a, libcc.a and libm.a for the shim with every object made by cc, the first compiler, where
    --lib's are GCC's: libsurf's sources as the Makefile lists them (but syscalls.c and sysgate.S, in whose place
    the shim's syscalls.c stands), the shim's crt0.S, and user/cc/rt. The folder, or None with the failure said."""
    obj = lib / 'obj'
    obj.mkdir(parents=True, exist_ok=True)
    for old in list(obj.glob('*.o')) + list(lib.glob('*.a')) + list(lib.glob('*.o')):
        old.unlink()
    shim = 'tests/cc/linuxrt'
    made = {'surf': [], 'cc': []}
    jobs = [('surf', s) for s in libsurf if Path(s).name not in ('syscalls.c', 'sysgate.S')]
    jobs += [('surf', shim + '/syscalls.c'), ('crt0', shim + '/crt0.S')] + [('cc', s) for s in libcc]
    t0 = time.time()
    for kind, src in jobs:
        out = lib / 'crt0.o' if kind == 'crt0' else obj / (Path(src).stem + '.o')
        status, _, _, said = run([cc, '-Iuser/include', '-Iinclude', '-c', src, '-o', out], env)
        if status != 0 or not out.is_file():
            print(f'the libraries by cc: {cc} could not compile {src} (status {status}):')
            print('    ' + '\n    '.join(said.strip().splitlines()[-15:]))
            return None
        if kind in made:
            made[kind].append(out)
    for name, members in (('libsurf.a', made['surf']), ('libcc.a', made['cc']), ('libm.a', [])):
        r = subprocess.run([str(ar), 'rcs', str(lib / name)] + [str(m) for m in members], stdin=subprocess.DEVNULL,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=SECONDS)
        if r.returncode != 0:
            print(f'the libraries by cc: {ar} rcs {name}: status {r.returncode}: {r.stdout.decode("utf-8", "replace")[-400:]}')
            return None
    print(f'the libraries by cc: crt0.o, libsurf.a ({len(made["surf"])} objects), libcc.a ({len(made["cc"])}) and an empty '
          f'libm.a in {time.time() - t0:.1f} s')
    return lib


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--cc', required=True, help='the first cc: the host tool GCC built')
    ap.add_argument('--lib', required=True, help='crt0.o, libsurf.a and libcc.a on the Linux shim')
    ap.add_argument('--include', default='user/include')
    ap.add_argument('--work', required=True, help='where the rounds are built (DIR/2, DIR/3, ...)')
    ap.add_argument('--rounds', type=int, default=3, help='the last cc made (3: the second and the third; the default)')
    ap.add_argument('--ar', help='with --libsurf: the toolchain\'s ar as a host tool')
    ap.add_argument('--libsurf', help='libsurf\'s sources, in one word: the libraries are made by the first cc too')
    ap.add_argument('--libcc', help='with --libsurf: libcc.a\'s sources, in one word')
    ap.add_argument('-v', '--verbose', action='store_true')
    a = ap.parse_args()
    if platform.system() != 'Linux' or platform.machine() not in ('x86_64', 'i386', 'i486', 'i586', 'i686', 'amd64'):
        print(f'tests/cc/bootstrap.py: skipped: this host ({platform.system()} {platform.machine()}) cannot run i386 '
              'Linux programs; run it in Docker')
        return 0
    env = dict(os.environ, SURFCC_LIB=str(Path(a.lib).resolve()), SURFCC_INCLUDE=str((REPO / a.include).resolve()),
               LINUXRT_HEAP='1')
    work = Path(a.work).resolve()
    cc = Path(a.cc).resolve()
    if a.libsurf:
        if not a.ar or not a.libcc:
            ap.error('--libsurf needs --ar and --libcc')
        lib = own_lib(cc, Path(a.ar).resolve(), work / 'lib', a.libsurf.split(), a.libcc.split(), env)
        if lib is None:
            print('BOOTSTRAP FAILED')
            return 1
        env['SURFCC_LIB'] = str(lib)
    made = {}
    for n in range(2, a.rounds + 1):
        cc = round_(n, cc, work / str(n), env, a.verbose)
        if cc is None:
            print('BOOTSTRAP FAILED')
            return 1
        made[n] = cc
    last = made[a.rounds]
    same = len(made) > 1
    for n in range(3, a.rounds + 1):
        x, y = made[n - 1].read_bytes(), made[n].read_bytes()
        if x == y:
            print(f'cc {n - 1} and cc {n}: the same bytes')
            continue
        same = False
        at = next((i for i in range(min(len(x), len(y))) if x[i] != y[i]), min(len(x), len(y)))
        print(f'cc {n - 1} and cc {n} DIFFER ({len(x)} and {len(y)} bytes, first at byte {at})')
        first = None
        for src in sources():                   # in the order they are compiled and linked
            name = src[:-2].replace('/', '_') + '.o'
            if (made[n - 1].parent / name).read_bytes() != (made[n].parent / name).read_bytes():
                first = (name, src)
                break
        if first:
            print(f'    the first object that differs: {first[0]} (user/cc/{first[1]}): {made[n - 1].parent / first[0]} '
                  f'and {made[n].parent / first[0]}')
        else:
            print('    every object is the same in both: the two links differ')
        break
    hello = work / 'hello'
    status, _, _, said = run([last, 'rootfs/share/cc/hello.c', '-o', hello], env)
    ran = None
    if status == 0:
        hello.chmod(0o755)
        ran = subprocess.run([str(hello)], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                             timeout=60)
        print(f'cc {a.rounds} builds hello.c, which says {ran.stdout.decode("utf-8", "replace").strip()!r} (status {ran.returncode})')
    else:
        print(f'cc {a.rounds} could not build hello.c (status {status}): {said.strip()[-400:]}')
    ok = same and ran is not None and ran.returncode == 0
    print('BOOTSTRAP PASS' if ok else 'BOOTSTRAP FAILED')
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
