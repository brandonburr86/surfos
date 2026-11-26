#!/usr/bin/env python3
"""The program cpp as a program (11/22/26, the C toolchain, track cpp): what its main adds to cpp_run().

    python3 tests/host/cpp/tool.py build/O0/host/tc/cpp [build/O0/host/cpp_write0]

Options in both their forms, standard input, -x, -o (the file replaced only when all went well, and nothing left
beside it), the folder SURFCC_INCLUDE names, __DATE__ and __TIME__ in C's shape, and the three statuses. The
preprocessing itself is test_cpp's and oracle.py's. The second program, when it is given, is the same cpp built
so that a write to a file writes nothing (tests/host/cpp/write0.h).
"""
import os
import re
import subprocess
import sys
import tempfile

checks = failures = 0


def check(what, ok, shown=''):
    global checks, failures
    checks += 1
    if not ok:
        failures += 1
        print('FAIL %s\n%s' % (what, shown))


def main(argv):
    if len(argv) not in (2, 3):
        print(__doc__)
        return 2
    cpp = os.path.abspath(argv[1])
    write0 = os.path.abspath(argv[2]) if len(argv) == 3 else None
    with tempfile.TemporaryDirectory() as d:
        def run(args, text=None, env=None, prog=None):
            e = dict(os.environ)
            e.pop('SURFCC_INCLUDE', None)
            e.pop('CLI_FAIL', None)
            e.update(env or {})
            p = subprocess.run([prog or cpp] + args, cwd=d, input=text, env=e, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            return p.returncode, p.stdout.decode('latin-1'), p.stderr.decode('latin-1')

        def put(name, text):
            os.makedirs(os.path.dirname(os.path.join(d, name)), exist_ok=True)
            with open(os.path.join(d, name), 'w') as f:
                f.write(text)

        put('a.c', '#include "a.h"\n#include <b.h>\nint v = A + B + N;\n')
        put('a.h', '#define A 1\n')
        put('inc/b.h', '#ifndef N\n#define N 0\n#endif\n#define B 2\n')
        put('sys/b.h', '#define B 3\n#define N 9\n')
        put('bad.c', 'int a;\n#error no\n')

        r = run(['-I', 'inc', 'a.c'])
        check('a file, -I dir', r == (0, '# 1 "a.c"\n\n\nint v = 1 + 2 + 0;\n', ''), r)
        r = run(['-P', '-Iinc', '-DN=7', 'a.c'])
        check('-P, -Idir, -Dname=value', r == (0, 'int v = 1 + 2 + 7;\n', ''), r)
        r = run(['a.c', '-P', '-I', 'inc', '-D', 'N'])
        check('options after the file, -D name', r == (0, 'int v = 1 + 2 + 1;\n', ''), r)
        r = run(['-P', '-I', 'inc', '-DN=5', '-UN', '-U', 'A', 'a.c'])
        check('-U after every -D', r == (0, 'int v = 1 + 2 + 0;\n', ''), r)
        r = run(['-P', 'a.c'], env={'SURFCC_INCLUDE': 'sys'})
        check('SURFCC_INCLUDE', r == (0, 'int v = 1 + 3 + 9;\n', ''), r)
        r = run(['-P', '-Iinc', 'a.c'], env={'SURFCC_INCLUDE': 'sys'})
        check('-I before the system folder', r == (0, 'int v = 1 + 2 + 0;\n', ''), r)
        r = run(['-P', 'a.c'])
        check('a header that is nowhere', r[0] == 1 and r[2].startswith('a.c:2: error: b.h: no such file\n'), r)

        r = run(['-P'], b'#define X(a) [a]\nX(__FILE__)\n')
        check('standard input', r == (0, '["<stdin>"]\n', ''), r)
        r = run(['-P', '-', '-DY=2'], b'#include "a.h"\nA Y\n')
        check('- is standard input', r == (0, '1 2\n', ''), r)
        r = run(['-P'], b'__DATE__ __TIME__\n')
        check('__DATE__ and __TIME__', r[0] == 0 and re.fullmatch(
            r'"[A-Z][a-z][a-z] [ 123][0-9] [0-9]{4}" "[0-2][0-9]:[0-5][0-9]:[0-6][0-9]"\n', r[1]), r)

        r = run(['-P', '-Iinc', '-o', 'out.i', 'a.c'])
        check('-o writes the file', r == (0, '', '') and open(os.path.join(d, 'out.i')).read() == 'int v = 1 + 2 + 0;\n', r)
        r = run(['-P', '-oout.i', 'bad.c'])
        check('-o keeps the file when there were errors',
              r == (1, '', 'bad.c:2: error: #error no\n') and open(os.path.join(d, 'out.i')).read() == 'int v = 1 + 2 + 0;\n', r)
        check('nothing is left beside it', sorted(n for n in os.listdir(d) if 'out' in n) == ['out.i'], os.listdir(d))
        r = run(['-P', 'bad.c'])
        check('errors: the text is still written, status 1', r == (1, 'int a;\n', 'bad.c:2: error: #error no\n'), r)
        r = run(['-P', '-o', 'nowhere/out.i', 'a.h'])
        check('an output that cannot be made', r[0] == 2 and r[1] == '' and r[2].startswith('cpp: nowhere/out.i: '), r)

        # a write that fails, and one that writes nothing: said, status 2, the old file kept, nothing left beside it
        r = run(['-P', '-Iinc', '-DN=1', '-o', 'out.i', 'a.c'], env={'CLI_FAIL': 'write:1'})
        check('-o: a write that fails', r[0] == 2 and r[1] == '' and r[2] == 'cpp: out.i: No space left on device\n'
              and open(os.path.join(d, 'out.i')).read() == 'int v = 1 + 2 + 0;\n'
              and sorted(n for n in os.listdir(d) if 'out' in n) == ['out.i'], (r, os.listdir(d)))
        if write0:
            r = run(['-P', '-Iinc', '-DN=1', '-o', 'out.i', 'a.c'], prog=write0)
            check('-o: a write that writes nothing', r[0] == 2 and r[1] == '' and r[2] == 'cpp: out.i: nothing more could be written\n'
                  and open(os.path.join(d, 'out.i')).read() == 'int v = 1 + 2 + 0;\n'
                  and sorted(n for n in os.listdir(d) if 'out' in n) == ['out.i'], (r, os.listdir(d)))
            r = run(['-P', '-Iinc', 'a.c'], prog=write0)
            check('standard output is written as ever by that program', r == (0, 'int v = 1 + 2 + 0;\n', ''), r)

        r = run(['nothere.c'])
        check('a file that is not there is trouble: status 2', r[0] == 2 and r[1] == '' and r[2].startswith('cpp: error: cannot read nothere.c: '), r)
        r = run(['-P', '-DX\n#define Y 2', '-U', 'A\n#define Z 3', 'a.h'], b'')
        check('-D and -U take a name', r[0] == 1 and r[1] == '' and r[2].count('must be a name') == 2, r)
        r = run(['-P', '-x', 'assembler-with-cpp', '-DR=%eax'], b"# it's a comment\n#ifdef __ASSEMBLER__\n    pushl R\n#endif\n")
        check('-x assembler-with-cpp', r == (0, "# it's a comment\n    pushl %eax\n", ''), r)
        r = run(['-P', '-xassembler-with-cpp', '-x', 'c'], b"__ASSEMBLER__\n")
        check('-x c, the last -x counts', r == (0, "__ASSEMBLER__\n", ''), r)
        for args, said in ((['-z', 'a.c'], 'cpp: unknown option: -z\n'), (['a.c', '-I'], 'cpp: this option needs something after it: -I\n'),
                           (['-x'], 'cpp: this option needs something after it: -x\n'),
                           (['-x', 'pascal', 'a.c'], 'cpp: -x takes c or assembler-with-cpp, not: pascal\n'),
                           (['a.c', 'a.h'], 'cpp: one file at a time: a.h\n'), (['--help'], 'cpp: unknown option: --help\n')):
            r = run(args)
            check('usage: %s' % ' '.join(args), r[0] == 2 and r[1] == '' and r[2].startswith(said + 'usage: cpp [-P]'), r)

    print('cpp tool: %d checks, %d failures' % (checks, failures))
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
