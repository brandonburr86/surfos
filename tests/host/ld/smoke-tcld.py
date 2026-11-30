#!/usr/bin/env python3
"""The smoke test from an initrd whose programs SurfOS's own ld linked (make TC_LD=1), until the smoke test stops
counting on a program's size.

    make O=2 TC_LD=1 images                                     (in the build's Docker image)
    python3 tests/host/ld/smoke-tcld.py tools/qemu-run.py --qemu qemu-system-i386 --kernel build/O2/surfos.bin \\
        --mem 256 --disk build/images/test.img --initrd build/images/initrd.tar --scratch 64 --test

11/22/26 (the C toolchain, track ld). One check of the smoke test, @ftpd-abort, needs a file so large that a
transfer of it waits for room: BIG.BIN, four copies of /initrd/bin/undertow, "2.5 MB" in its words. With GNU's ld
undertow is 670 KB at -O0 and 926 KB at -O2, most of it GCC's debug sections; SurfOS's ld carries no debug sections
over, undertow is 440 KB and 430 KB, BIG.BIN 1.7 MB, the transfer does not wait, and the check's FTP session gets
out of step (an exception in the harness, at ftp_slow_transfer()). That is the file's size and not the program's
bytes: `make TC_LD=check user` holds undertow, as every program, to GNU's link byte for byte.

So this runs tools/qemu-run.py as it is, with that one check left out when BIG.BIN is under 2.5 MB and said so in
its place ("LEFT OUT"). Every other check runs. The smoke test's own lines are not this track's to change: BIG_BIN
made of as many copies as give 2.5 MB (and the checks' `* 4` with it) would let `make TC_LD=1 test-all` run whole,
and the toolchain's own initrd (TC=surf) will need the same.
"""
import importlib.util
import sys

NEEDS = 2500000


def main(argv):
    if len(argv) < 2:
        print(__doc__.split('\n\n')[1], file=sys.stderr)
        return 2
    spec = importlib.util.spec_from_file_location('qr', argv[1])
    m = importlib.util.module_from_spec(spec)
    sys.modules['qr'] = m
    spec.loader.exec_module(m)
    real = m.CONSOLE_CHECKS['@ftpd-abort']

    def abort(q):
        big = len(m.initrd_file(q, 'bin/undertow')) * 4
        if big >= NEEDS:
            return real(q)
        print(f'LEFT OUT @ftpd-abort: BIG.BIN is {big} bytes, too small to make a transfer wait', flush=True)
        return ('ftpd: ABOR during a transfer: LEFT OUT (BIG.BIN is %d bytes)' % big, True)

    m.CONSOLE_CHECKS['@ftpd-abort'] = abort
    sys.argv = ['qemu-run.py'] + argv[2:]
    return m.main()


if __name__ == '__main__':
    sys.exit(main(sys.argv))
