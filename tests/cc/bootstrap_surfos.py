#!/usr/bin/env python3
"""The bootstrap on SurfOS itself, in QEMU (11/30/26, the C toolchain, track rt, stage 2).

    tests/cc/bootstrap_surfos.py --kernel BUILD/surfos.bin --initrd IMAGES/initrd.tar --work DIR
                                 [--qemu qemu-system-i386] [--mem 256] [--rounds 3] [-v]

SurfOS is booted with the initrd as it is (cc in /initrd/bin, the headers and libraries in /initrd/include and
/initrd/lib) and a disk made here: a FAT32 volume (tools/mkimage.py's make_fat32) holding the toolchain's own
sources at their places in the tree (user/cc/..., and user/bin/saveutil.h, which the driver and ld include by
that path). On it, at /hda1, the cc of the initrd (the first: built where the initrd was) compiles the 29 sources
one by one and links them into a second cc, B2/cc; that one does the same into a third, B3/cc; and cmp, on
SurfOS, says whether the two are the same bytes (sha256sum's lines are printed too). Last, the newest cc builds
/initrd/share/cc/hello.c and the program runs.

What is measured, per round: how long the compiles and the link took (surfsh's time, the guest's own clock; the
host's seconds beside it), the slowest compile, and how much memory the largest compile and the link needed.
The memory is memstat's: it keeps the fewest frames ever left free since the boot, so the free frames at the
prompt less that number, after the compiles and again after the link, is the most any one program held then
(nothing else runs). When the link took no new low, it needed no more than the largest compile did, and that is
what is said.

The commands are typed on the serial console as a person would type them. Two of SurfOS's limits shape them, and
neither stops the bootstrap: a console line holds 255 characters and a program takes 128 arguments of 255 bytes
each, so the link names its 29 objects with a wildcard (cc B2/*.o -o B2/cc: surfsh expands it, 31 words), where
the names written out would be some 430 characters. The objects are therefore linked in the order of their
names, in both rounds alike.

Not part of make unittest or test-all: make test-tc-rt-bootstrap runs it (a boot, some minutes). The status is 0
when the second and the third cc are the same bytes and hello ran.
"""
import argparse
import importlib.util
import re
import sys
import time
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent.parent


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def sources():
    """the Makefile's TCCC_OBJ, as paths under user/cc (tests/cc/bootstrap.py has the same list)"""
    cc = REPO / 'user' / 'cc'
    out = ['driver/main.c', 'driver/driver.c', 'tcbuf.c', 'tcfile.c']
    out += ['cpp/' + n for n in ('lex.c', 'cpp.c', 'direct.c', 'macro.c', 'expr.c')]
    out += sorted('cc1/' + p.name for p in (cc / 'cc1').glob('*.c') if p.name != 'main.c')
    out += sorted('as/' + p.name for p in (cc / 'as').glob('*.c') if p.name != 'main.c')
    out += ['ld/' + n for n in ('link.c', 'output.c', 'elfread.c', 'archive.c')]
    return out


def disk_files():
    """what the disk holds: every .c and .h of the five folders, the three files beside them, saveutil.h"""
    files = {}
    cc = REPO / 'user' / 'cc'
    for folder in ('driver', 'cpp', 'cc1', 'as', 'ld'):
        for p in sorted((cc / folder).iterdir()):
            if p.suffix in ('.c', '.h'):
                files[f'user/cc/{folder}/{p.name}'] = p.read_bytes()
    for name in ('tc.h', 'tcbuf.c', 'tcfile.c'):
        files[f'user/cc/{name}'] = (cc / name).read_bytes()
    files['user/bin/saveutil.h'] = (REPO / 'user' / 'bin' / 'saveutil.h').read_bytes()
    return files


class Guest:
    def __init__(self, q, prompt, verbose):
        self.q, self.prompt, self.verbose = q, prompt, verbose

    def run(self, line, timeout=60):
        """type a line, wait for the next prompt; (what the console showed for it, the host's seconds)"""
        start, t0 = len(self.q.transcript), time.time()
        self.q.send(line + '\n')
        if not self.q.expect(self.prompt, timeout):
            raise RuntimeError(f'no prompt {timeout} s after: {line}')
        text = self.q.transcript[start:].decode('utf-8', 'replace').replace('\r', '')
        text = re.sub(r'\x1b\[[0-9;?]*[A-Za-z]', '', text)
        if self.verbose:
            print(text.rstrip()[-600:])
        return text, time.time() - t0

    def status(self, line, timeout=60):
        """the same with the command's status: (status, real seconds as surfsh's time says or None, host seconds, text)"""
        text, host = self.run(line + '; echo "bs-status=$?"', timeout)
        m = re.search(r'^bs-status=(\d+)', text, re.M)
        real = re.search(r'real (\d+\.\d+) s', text)
        return (int(m.group(1)) if m else -1), (float(real.group(1)) if real else None), host, text

    def memory(self):
        """memstat: (free frames now, the fewest ever left)"""
        text, _ = self.run('memstat')
        free = re.search(r'Free physical pages: (\d+) of (\d+)', text)
        low = re.search(r'fewest left (\d+)', text)
        if not free or not low:
            raise RuntimeError('memstat did not say its two numbers:\n' + text[-600:])
        return int(free.group(1)), int(low.group(1))


def one_round(g, n, cc, verbose):
    """every source by cc into B<n>, then the link; a line of figures, or an exception with what failed"""
    g.run(f'mkdir B{n}')
    free, low0 = g.memory()
    guest_total, host_total, slow = 0.0, 0.0, (0.0, '')
    for src in sources():
        obj = f'B{n}/{src[:-2].replace("/", "_")}.o'
        status, real, host, text = g.status(f'time {cc} -Iuser/cc -c user/cc/{src} -o {obj}', 900)
        if status != 0:
            raise RuntimeError(f'round {n}: {cc} could not compile user/cc/{src} (status {status}):\n{text[-1500:]}')
        guest_total += real or 0.0
        host_total += host
        if (real or 0.0) > slow[0]:
            slow = (real or 0.0, src)
        if verbose:
            print(f'    {src}: {real} s')
    _, low1 = g.memory()
    status, link_real, link_host, text = g.status(f'time {cc} B{n}/*.o -o B{n}/cc', 900)
    if status != 0:
        raise RuntimeError(f'round {n}: {cc} could not link B{n}/cc (status {status}):\n{text[-1500:]}')
    _, low2 = g.memory()
    size, _ = g.run(f'ls -l B{n}/cc')
    m = re.search(r'(\d{5,})', size.split('\n', 1)[1] if '\n' in size else size)
    page = 4
    if low1 < low0:
        compile_mem = f'{(free - low1) * page} KB'
    else:
        compile_mem = (f'under {(free - low0) * page} KB (memstat\'s low is since the boot, and something before this '
                       'round left fewer frames free than any of its compiles)')
    if low2 < low1:
        link_mem = f'{(free - low2) * page} KB'
    else:
        link_mem = f'no more than the largest compile ({(free - low1) * page} KB: memstat\'s low did not move)'
    print(f'round {n} (by {cc}): {len(sources())} compiles in {guest_total:.1f} s of the guest\'s clock ({host_total:.0f} s '
          f'here), the slowest {slow[0]:.2f} s ({slow[1]}); the link {link_real} s ({link_host:.0f} s here); '
          f'memory: the largest compile {compile_mem}, the link {link_mem} ({free} frames free at the prompt); '
          f'cc is {m.group(1) if m else "?"} bytes')
    return f'/hda1/B{n}/cc'


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--kernel', required=True)
    ap.add_argument('--initrd', required=True)
    ap.add_argument('--work', required=True, help='where the disk image is made')
    ap.add_argument('--qemu', default='qemu-system-i386')
    ap.add_argument('--mem', default='256')
    ap.add_argument('--rounds', type=int, default=3, help='the last cc made (3: the second and the third; the default)')
    ap.add_argument('-v', '--verbose', action='store_true', help='everything the console shows')
    a = ap.parse_args()
    for f in (a.kernel, a.initrd):
        if not Path(f).is_file():
            print(f'bootstrap_surfos.py: {f} is not there (make all images)', file=sys.stderr)
            return 2
    qr = load('qemu_run', REPO / 'tools' / 'qemu-run.py')
    mk = load('mkimage', REPO / 'tools' / 'mkimage.py')
    work = Path(a.work)
    work.mkdir(parents=True, exist_ok=True)
    disk = work / 'sources.img'
    files = disk_files()
    mk.make_fat32(str(disk), files, size_mb=96, label='CCBOOT', cluster_bytes=1024, serial=0x0CCB0075)
    print(f'{disk}: FAT32, {len(files)} files of the toolchain\'s sources, {sum(len(v) for v in files.values())} bytes')

    q = qr.Qemu(a.kernel, a.qemu, a.mem, [], None, None, str(disk), a.initrd, False, False, '', 0)
    ok = False
    try:
        if not q.expect(qr.PROMPT, 120):
            print(q.text()[-3000:])
            print('(no shell prompt on the serial console)')
            return 1
        g = Guest(q, qr.PROMPT, a.verbose)
        text, _ = g.run('cd /hda1; ls user/cc/tc.h; echo "bs-there=$?"')
        if 'bs-there=0' not in text:
            print('the sources are not at /hda1 (the disk as SurfOS sees it):\n' + text[-1500:])
            return 1
        cc, made = '/initrd/bin/cc', {}
        for n in range(2, a.rounds + 1):
            cc = one_round(g, n, cc, a.verbose)
            made[n] = cc
        last, before = a.rounds, a.rounds - 1
        same = False
        if before in made:
            text, _ = g.run(f'cmp B{before}/cc B{last}/cc; echo "bs-cmp=$?"', 300)
            same = re.search(r'^bs-cmp=0', text, re.M) is not None
            sums, _ = g.run(f'sha256sum B{before}/cc B{last}/cc', 300)
            for line in sums.splitlines():
                if re.match(r'^[0-9a-f]{64} ', line):
                    print('    ' + line)
            if same:
                print(f'cc {before} and cc {last}: the same bytes (cmp on SurfOS)')
            else:
                print(f'cc {before} and cc {last} DIFFER (cmp on SurfOS):\n' + text[-800:])
                for src in sources():
                    obj = src[:-2].replace('/', '_') + '.o'
                    t, _ = g.run(f'cmp B{before}/{obj} B{last}/{obj}; echo "bs-cmp=$?"', 300)
                    if not re.search(r'^bs-cmp=0', t, re.M):
                        print(f'    the first object that differs: {obj} (user/cc/{src})')
                        break
        status, _, _, text = g.status(f'B{last}/cc /initrd/share/cc/hello.c -o HELLO', 600)
        ran = ''
        if status == 0:
            status, _, _, ran = g.status('/hda1/HELLO', 60)
        said = [l for l in ran.splitlines() if l.strip() and 'bs-status' not in l and 'HELLO' not in l]
        print(f'cc {last} builds hello.c, which says {said[0].strip() if said else "nothing"!r} (status {status})')
        ok = same and status == 0 and bool(said)
        if not ok:
            print('---- the end of the serial console ----\n' + q.text()[-3000:])
    except RuntimeError as e:
        print(e)
        print('---- the end of the serial console ----\n' + q.text()[-3000:])
    finally:
        q.close()
        if disk.exists():
            disk.unlink()
    print('BOOTSTRAP ON SURFOS PASS' if ok else 'BOOTSTRAP ON SURFOS FAILED')
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
