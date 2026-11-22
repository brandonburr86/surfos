#!/usr/bin/env python3
"""SurfOS's own linker in the place of GNU's ld, for the Makefile's TC_LD switch.

    python3 tests/host/ld/tcld.py [--check] TC-LD -- <the arguments the Makefile gives GNU's ld>

11/22/26 (the C toolchain, track ld). The Makefile links every user program with
    $(LD) -m elf_i386 -nostdlib --gc-sections -T user/user.ld -o PROGRAM crt0.o OBJECTS... libsurf.a ...
and with TC_LD=1 this script is $(LD) for them. It takes "-T user/user.ld" out, since user/cc/ld/ has that
layout built in and reads no script (any other script is refused here, not ignored), and runs TC-LD with the rest.

With --check (TC_LD=check) the program is also linked by GNU's ld, from copies of the objects whose string
sections have their merge marks taken off (elfcmp.py says why), and the two programs must be the same: every
loaded section's address and bytes, every symbol. A difference fails the build. This is the linker's oracle on
every program SurfOS has; it needs GNU's ld and objcopy for the i386 (the build's Docker image).
"""
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join('user', 'user.ld')


def main(argv):
    args = argv[1:]
    check = bool(args) and args[0] == '--check'
    if check:
        args = args[1:]
    if len(args) < 3 or args[1] != '--':
        print(__doc__.split('\n\n')[1], file=sys.stderr)
        return 2
    tc_ld, gnu = args[0], args[2:]
    ours, i, out = [], 0, 'a.out'
    while i < len(gnu):
        a = gnu[i]
        if a == '-T' and i + 1 < len(gnu):
            if os.path.normpath(gnu[i + 1]) != SCRIPT:
                print(f'tcld: -T {gnu[i + 1]}: only {SCRIPT} is the layout SurfOS\'s ld has', file=sys.stderr)
                return 2
            i += 2
            continue
        if a == '-o' and i + 1 < len(gnu):
            out = gnu[i + 1]
        ours.append(a)
        i += 1
    r = subprocess.run([tc_ld] + ours).returncode
    if r or not check:
        return r

    sys.path.insert(0, HERE)
    import elfcmp
    tmp = tempfile.mkdtemp(prefix='tcld-')
    try:
        theirs, n = [], 0
        for i, a in enumerate(gnu):
            if not a.startswith('-') and a.endswith(('.o', '.a')) and (i == 0 or gnu[i - 1] not in ('-o', '-T')):
                copy = os.path.join(tmp, f'{n}-{os.path.basename(a)}')
                n += 1
                subprocess.run(['objcopy', '--set-section-flags', '.rodata*=alloc,readonly,data', a, copy], check=True)
                theirs.append(copy)
            elif i and gnu[i - 1] == '-o':
                theirs.append(os.path.join(tmp, 'gnu.out'))
            else:
                theirs.append(a)
        subprocess.run(['ld'] + theirs, check=True)
        bad = elfcmp.compare(os.path.join(tmp, 'gnu.out'), out)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    for line in bad:
        print(f'tcld: {out}: {line}', file=sys.stderr)
    if bad:
        print(f'tcld: {out}: SurfOS\'s ld and GNU\'s ld disagree', file=sys.stderr)
        os.remove(out)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
