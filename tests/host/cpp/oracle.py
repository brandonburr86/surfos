#!/usr/bin/env python3
"""The preprocessor against GCC's (11/22/26, the C toolchain, track cpp).

Every .c and .h under user/ goes through SurfOS's cpp (the host tool, build/O*/host/tc/cpp) and through
gcc -E -P, and what comes out must be the same tokens in the same order; white space does not count. Both
are given the same folders and the same predefined names: GCC with -undef, which leaves it the standard's
names, and with those of SurfOS's cpp as -D. A file that GCC refuses (a header it cannot find from here,
an #error) must be refused by cpp too.

    python3 tests/host/cpp/oracle.py build/O0/host/tc/cpp            every file; status 1 when any differs
    python3 tests/host/cpp/oracle.py --cc clang CPP FILE...          another compiler, these files only
    python3 tests/host/cpp/oracle.py --keep CPP                      write kept/*.gcc anew from the GCC here

tests/host/cpp/kept/ holds sources made to be hard (which names are replaced again, __LINE__ over several
lines, #if's arithmetic, tokens that meet) and beside each what GCC 12.2 made of it, kept. cpp is held to the
kept text token for token everywhere, GCC or not; where there is a GCC, it is held to it too, so the kept
text stays true.

Where there is no GCC (the Mac's gcc is clang, whose __LINE__ in a call over several lines differs) the
files under user/ are not compared, which the test says, and it passes on the kept ones: make unittest runs
in Docker, where there is one.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

# What SurfOS's cpp predefines (user/cc/cpp/cpp.c): GCC is told the same.
PREDEFINED = ['__i386__=1', '__surfos__=1', '__SURFCC__=1', '__CHAR_BIT__=8', '__SIZEOF_INT__=4',
              '__SIZEOF_LONG__=4', '__SIZEOF_POINTER__=4', '__SIZE_TYPE__=unsigned int', '__PTRDIFF_TYPE__=int']
# The clock is not the same twice: both are told the time.
CLOCK = ['__DATE__="Nov 22 2026"', '__TIME__="12:00:00"']
# Where both look for headers: libsurf's, then the kernel's (libsurf's own sources see them), then the folders
# some programs' rules add in the Makefile, so that their files are compared too and not refused by both.
FOLDERS = ['user/include', 'include', 'user/undertow', 'user/bin', 'third_party/mbedtls/include',
           'user/cc']                   # 11/30/26: the toolchain's own sources include "tc.h" from there
KEPT = 'tests/host/cpp/kept'

TOKEN = re.compile(r'''
      L?"(?:\\.|[^"\\\n])*"
    | L?'(?:\\.|[^'\\\n])*'
    | [A-Za-z_][A-Za-z0-9_]*
    | \.?[0-9](?:[eEpP][+-]|[A-Za-z0-9_.])*
    | %:%: | \.\.\. | <<= | >>=
    | -> | \+\+ | -- | << | >> | <= | >= | == | != | && | \|\| | \*= | /= | %= | \+= | -= | &= | \^= | \|= | \#\#
    | <: | :> | <% | %> | %:
    | \S
''', re.X)


def tokens(text):
    return TOKEN.findall(text)


def run(argv):
    p = subprocess.run(argv, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return p.returncode, p.stdout.decode('latin-1'), p.stderr.decode('latin-1')


def is_gcc(cc):
    try:
        code, out, _ = run([cc, '--version'])
    except OSError:
        return False
    return code == 0 and 'Free Software Foundation' in out


def corpus():
    found = []
    for folder, _, names in os.walk(os.path.join(ROOT, 'user')):
        for name in names:
            if name.endswith('.c') or name.endswith('.h'):
                found.append(os.path.relpath(os.path.join(folder, name), ROOT))
    return sorted(found)


def flags():
    gcc_flags = ['-E', '-P', '-x', 'c', '-std=gnu99', '-nostdinc', '-undef', '-w']
    cpp_flags = ['-P']
    for d in PREDEFINED:
        gcc_flags.append('-D' + d)
    for d in CLOCK:
        gcc_flags.append('-D' + d)
        cpp_flags.append('-D' + d)
    for f in FOLDERS:
        if os.path.isdir(os.path.join(ROOT, f)):
            gcc_flags.append('-I' + f)
            cpp_flags.append('-I' + f)
    return gcc_flags, cpp_flags


def differ(path, who, a, b):
    i = 0
    while i < len(a) and i < len(b) and a[i] == b[i]:
        i += 1
    print('FAIL %s: token %d differs (%d %s, %d from cpp)' % (path, i, len(a), who, len(b)))
    print('    %s: ... %s' % (who, ' '.join(a[max(0, i - 8):i + 8])))
    print('    cpp: ... %s' % ' '.join(b[max(0, i - 8):i + 8]))


def kept(cpp, cc, live, keep):
    """the kept sources against the kept text of GCC's, and against the GCC here when there is one"""
    gcc_flags, cpp_flags = flags()
    names = sorted(n for n in os.listdir(os.path.join(ROOT, KEPT)) if n.endswith('.c'))
    wrong = ntokens = 0
    for name in names:
        path = KEPT + '/' + name
        text = os.path.join(ROOT, path[:-2] + '.gcc')
        if keep:
            gcode, gout, gerr = run([cc] + gcc_flags + [path])
            if gcode != 0:
                print('FAIL %s: %s refused it\n%s' % (path, cc, gerr[-600:]))
                wrong += 1
                continue
            with open(text, 'w', encoding='latin-1') as f:
                f.write(gout)
        with open(text, encoding='latin-1') as f:
            want = tokens(f.read())
        mcode, mout, merr = run([cpp] + cpp_flags + [path])
        got = tokens(mout)
        if mcode != 0:
            print('FAIL %s: cpp ended with status %d\n%s' % (path, mcode, merr[-2000:]))
            wrong += 1
        elif got != want:
            differ(path, 'kept from GCC', want, got)
            wrong += 1
        else:
            ntokens += len(got)
        if live and not keep:
            gcode, gout, gerr = run([cc] + gcc_flags + [path])
            if gcode != 0 or tokens(gout) != want:
                print('FAIL %s: the text kept from GCC is not what the %s here makes of it (--keep writes it anew)' % (path, cc))
                wrong += 1
    print('cpp oracle: %d kept sources, %d tokens the same as GCC made of them%s, %d wrong'
          % (len(names), ntokens, ' (and the GCC here makes the same)' if live else '', wrong))
    return wrong


def main(argv):
    cc = 'gcc'
    forced = keep = False
    if len(argv) > 1 and argv[1] == '--keep':
        keep = True
        argv = argv[:1] + argv[2:]
    if len(argv) > 2 and argv[1] == '--cc':
        cc, forced = argv[2], True
        argv = argv[:1] + argv[3:]
    if len(argv) < 2:
        print(__doc__)
        return 2
    cpp = os.path.abspath(argv[1])
    files = argv[2:] or corpus()
    gcc = is_gcc(cc)
    if keep and not gcc:
        print('cpp oracle: --keep needs GCC, and %s is another compiler' % cc)
        return 2
    wrong_kept = 0 if argv[2:] else kept(cpp, cc, gcc, keep)
    if keep:
        return 1 if wrong_kept else 0
    if not forced and not gcc:
        print('cpp oracle: the files under user/ are not compared, there is no GCC here (%s is another compiler)' % cc)
        return 1 if wrong_kept else 0

    gcc_flags, cpp_flags = flags()
    same = refused = wrong = ntokens = 0
    for path in files:
        gcode, gout, gerr = run([cc] + gcc_flags + [path])
        mcode, mout, merr = run([cpp] + cpp_flags + [path])
        if mcode not in (0, 1):
            print('FAIL %s: cpp ended with status %d\n%s' % (path, mcode, merr[-2000:]))
            wrong += 1
            continue
        if gcode != 0:
            if mcode == 0:
                print('FAIL %s: %s refused it and cpp did not\n%s' % (path, cc, gerr[-600:]))
                wrong += 1
            else:
                refused += 1
            continue
        if mcode != 0:
            print('FAIL %s: cpp refused it and %s did not\n%s' % (path, cc, merr[-2000:]))
            wrong += 1
            continue
        g, m = tokens(gout), tokens(mout)
        if g == m:
            same += 1
            ntokens += len(g)
            continue
        wrong += 1
        differ(path, 'from ' + cc, g, m)
    print('cpp oracle: %d files, %d the same as %s token for token (%d tokens), %d refused by both, %d wrong'
          % (len(files), same, cc, ntokens, refused, wrong))
    if same == 0 and len(files) > 10:
        print('FAIL: nothing was compared')
        return 1
    return 1 if wrong or wrong_kept else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
