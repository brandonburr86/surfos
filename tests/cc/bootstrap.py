#!/usr/bin/env python3
"""The bootstrap in linux mode (11/30/26, the C toolchain, track rt, stage 2; the survey's first try).

    tests/cc/bootstrap.py --cc BUILD/host/tc/cc --lib BUILD/host/tc/linuxrt --work DIR [--rounds 3] [-v]

cc as GCC built it (the first) compiles the toolchain's own sources (cpp, cc1, as, ld, the driver, tcbuf, tcfile:
SurfOS's cc, not the host's, so without TC_HOST) into a second cc, linked against libsurf on the Linux shim
(tests/cc/linuxrt), where it runs as it would on SurfOS, under SurfOS's limits. The second compiles the same
sources into a third. The second and the third must be the same bytes: a compiler that compiles itself wrongly,
in any way that changes what it writes, shows here. This says so, object by object when they differ, with how
long each round took, its slowest compile and the most memory a compile had (the whole process as the host counts
it, which under an emulator is mostly the emulator, and from the second on what the program itself asked sbrk()
for: the shim says it with LINUXRT_HEAP). Last, the newest cc builds rootfs/share/cc/hello.c and the program runs.

It needs a host that runs i386 Linux programs (the devenv's Docker image); elsewhere it says so and is skipped.
A program that SurfOS's cc wrote is made executable here: SurfOS has no permissions, so its cc asks for none, and
the shim's open() gives every new file 0666. Every run is bounded (300 s). The status is 0 when the last two rounds are the same bytes and hello ran.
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
          f'{slow[0]:.2f} s ({slow[1]}); the largest process {big[0] // 1024} MB' + (f' ({big[1]})' if big[1] else '') +
          (f'; the most from sbrk(): a compile {heap_most[0]} KB ({heap_most[1]}), the link {link_heap} KB'
           if heap_most[0] else '') +
          f'; cc is {new.stat().st_size} bytes')
    return new


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--cc', required=True, help='the first cc: the host tool GCC built')
    ap.add_argument('--lib', required=True, help='crt0.o, libsurf.a and libcc.a on the Linux shim')
    ap.add_argument('--include', default='user/include')
    ap.add_argument('--work', required=True, help='where the rounds are built (DIR/2, DIR/3, ...)')
    ap.add_argument('--rounds', type=int, default=3, help='the last cc made (3: the second and the third; the default)')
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
    made = {}
    for n in range(2, a.rounds + 1):
        cc = round_(n, cc, work / str(n), env, a.verbose)
        if cc is None:
            print('BOOTSTRAP FAILED')
            return 1
        made[n] = cc
    last, before = made[a.rounds], made.get(a.rounds - 1)
    same = before is not None and last.read_bytes() == before.read_bytes()
    if before is not None:
        if same:
            print(f'cc {a.rounds - 1} and cc {a.rounds}: the same bytes')
        else:
            differ = [p.name for p in sorted(before.parent.glob('*.o'))
                      if p.read_bytes() != (last.parent / p.name).read_bytes()]
            x, y = before.read_bytes(), last.read_bytes()
            at = next((i for i in range(min(len(x), len(y))) if x[i] != y[i]), min(len(x), len(y)))
            print(f'cc {a.rounds - 1} and cc {a.rounds} DIFFER ({len(x)} and {len(y)} bytes, first at byte {at}); '
                  f'objects that differ: {" ".join(differ) or "none (the link differs)"}')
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
