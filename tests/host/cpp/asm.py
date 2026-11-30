#!/usr/bin/env python3
"""Assembly through the preprocessor (11/25/26, the C toolchain, track cpp).

    python3 tests/host/cpp/asm.py build/O0/host/tc/cpp

Every .S of libsurf (user/libsurf/) and of tests/host/cpp/kept/ goes through cpp -x assembler-with-cpp and
what comes out is assembled for the i386, with the line markers in and with -P. Where the host's own compiler
has an assembler's mode for its preprocessor (GCC and clang do), the same file goes through that too, and the
two objects must be the same bytes. The assembler is GNU's as --32, or clang's for the i386 where there is
none (the Mac); with neither, cpp is still run and must take every file, and the test says what it left out.

kept/mixed.S has the preprocessor's lines among the assembler's comments. kept/stmt_*.S (11/26/26, the third
review) are statements written on more than one line (a backslash, a call's arguments, a comment that ends
on the next line, data continued), which must reach the assembler as one line each, and macros with the
assembler's own # and with ## making %eax, $1 and .L1. kept/stmt_pragma.S (11/30/26, the fourth round) has a
#pragma between the arguments of a call, which assembly drops; clang's own mode refuses that file, so on the
Mac it is assembled and not compared.

On a machine that has the team's guard (../06-gates/tools/capped.py) every program started here runs under
it, 4 GB and 300 seconds.
"""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
FOLDERS = ['-Iuser/include', '-Iinclude']
KEPT = 'tests/host/cpp/kept'
CAPPED = os.path.join(ROOT, '..', '06-gates', 'tools', 'capped.py')


def run(argv):
    if os.path.exists(CAPPED):
        argv = [sys.executable, CAPPED, '--mem-gb', '4', '--seconds', '300', '--'] + argv
    try:
        p = subprocess.run(argv, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    except OSError as e:
        return 127, b'', str(e).encode()
    return p.returncode, p.stdout, p.stderr


def assemblers(tmp):
    """the ways there are here to assemble i386 text, each a function of (text file, object file)"""
    probe = os.path.join(tmp, 'probe.s')
    with open(probe, 'w') as f:
        f.write('    .text\n    movl $1, %eax\n')
    found = []
    for name, argv in (('GNU as', ['as', '--32', '-o']), ('clang', ['clang', '-target', 'i386-unknown-linux-gnu', '-c', '-x', 'assembler', '-o'])):
        obj = os.path.join(tmp, 'probe.o')
        if run(argv + [obj, probe])[0] == 0:
            found.append((name, argv))
    return found


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    cpp = os.path.abspath(argv[1])
    lib = os.path.join(ROOT, 'user', 'libsurf')
    files = ['user/libsurf/' + n for n in sorted(os.listdir(lib)) if n.endswith('.S')]
    files += [KEPT + '/' + n for n in sorted(os.listdir(os.path.join(ROOT, KEPT))) if n.endswith('.S')]
    checks = failures = compared = 0
    with tempfile.TemporaryDirectory() as tmp:
        ways = assemblers(tmp)
        for path in files:
            for flags in (['-P'], []):
                code, text, err = run([cpp] + flags + ['-x', 'assembler-with-cpp'] + FOLDERS + [path])
                checks += 1
                if code != 0 or err:
                    failures += 1
                    print('FAIL %s: cpp %s ended with status %d\n%s' % (path, ' '.join(flags), code, err.decode('latin-1')[-600:]))
                    continue
                mine = os.path.join(tmp, 'mine.s')
                with open(mine, 'wb') as f:
                    f.write(text)
                for name, way in ways:
                    obj = os.path.join(tmp, 'mine.o')
                    code, _, err = run(way + [obj, mine])
                    checks += 1
                    if code != 0:
                        failures += 1
                        print('FAIL %s: %s does not take what cpp %s made of it\n%s' % (path, name, ' '.join(flags), err.decode('latin-1')[-600:]))
                        continue
                    if flags != ['-P']:
                        continue
                    # the host compiler's preprocessor in its own assembler's mode, then the same assembler
                    code, text2, _ = run(['cc', '-E', '-P', '-x', 'assembler-with-cpp', '-undef', '-nostdinc', '-D__ASSEMBLER__=1'] + FOLDERS + [path])
                    theirs = os.path.join(tmp, 'theirs.s')
                    obj2 = os.path.join(tmp, 'theirs.o')
                    if code != 0:
                        continue
                    with open(theirs, 'wb') as f:
                        f.write(text2)
                    if run(way + [obj2, theirs])[0] != 0:
                        continue
                    checks += 1
                    compared += 1
                    if open(obj, 'rb').read() != open(obj2, 'rb').read():
                        failures += 1
                        print('FAIL %s: %s makes another object of cpp\'s text than of the host preprocessor\'s' % (path, name))
    how = ', '.join(n for n, _ in ways) if ways else 'no assembler here: nothing was assembled'
    print('cpp asm: %d files, %d checks, %d failures (%s; %d objects the same as through the host\'s preprocessor)'
          % (len(files), checks, failures, how, compared))
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
