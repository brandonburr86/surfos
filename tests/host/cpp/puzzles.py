#!/usr/bin/env python3
"""Generated puzzles of macro replacement, against clang's text (11/22/26, the C toolchain, track cpp).

    python3 tests/host/cpp/puzzles.py build/O0/host/tc/cpp           status 1 when any differs
    python3 tests/host/cpp/puzzles.py --keep CPP                     write kept/puzzles.clang anew (needs clang)
    python3 tests/host/cpp/puzzles.py --also gcc CPP                 and say how another compiler's text compares

Where the standard leaves open which names are replaced again when a text is scanned a second time, SurfOS's cpp
does as GCC and clang do (user/cc/cpp/macro.c says how). This holds it to that on programs made for the purpose:
macros that name themselves and each other, calls put off to a later scan by a macro that is empty, # and ##
on what comes, the same text scanned once, twice and three times. The programs are made here from a number, the
same on every machine (no library's random numbers), and what clang made of each is kept in
tests/host/cpp/kept/puzzles.clang; a program that clang refuses or warns about, or whose text is long, is not kept. cpp must write the
same tokens for every kept program, with or without a clang; where there is one, the kept text is held to it too,
so that it stays true. One program at a time: nothing here runs side by side.

A program made here is small (seven macros of three things at most, nothing nested deeper than two calls), but
macros that name each other can still grow without end when scanned. So no compiler is given a program before
cpp itself, which has a budget, has made a short text of it, and on a machine that has the team's guard
(../06-gates/tools/capped.py, 4 GB and 20 seconds) cpp and clang both run under it: a run the guard ends is an
input without an answer, which is counted and left out, never a difference.
"""
import os
import re
import signal
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
KEPT = os.path.join(ROOT, 'tests', 'host', 'cpp', 'kept', 'puzzles.clang')
PROGRAMS = 900          # the numbers tried when the text is kept; those clang takes without a word are the test
CAPPED = os.path.join(ROOT, '..', '06-gates', 'tools', 'capped.py')
ENDED = (124, 125)      # the guard's statuses: out of time, out of memory

TOKEN = re.compile(r'''
      L?"(?:\\.|[^"\\\n])*"
    | L?'(?:\\.|[^'\\\n])*'
    | [A-Za-z_][A-Za-z0-9_]*
    | \.?[0-9](?:[eEpP][+-]|[A-Za-z0-9_.])*
    | \.\.\. | <<= | >>=
    | -> | \+\+ | -- | << | >> | <= | >= | == | != | && | \|\| | \*= | /= | %= | \+= | -= | &= | \^= | \|= | \#\#
    | \S
''', re.X)

# What every program starts with: the tools of the trade.
HEAD = '''#define E
#define ID(x) x
#define ID2(x) ID(x)
#define ID3(...) ID2(ID2(__VA_ARGS__))
#define CAT(a, b) a ## b
#define XCAT(a, b) CAT(a, b)
#define STR(x) #x
#define XSTR(x) STR(x)
#define N()
#define LATER(m) m E
#define LATER2(m) m LATER(N) ()
'''


class Rng:
    """a generator of its own, so that a number gives the same program everywhere and for good"""

    def __init__(self, seed):
        self.x = (seed * 2654435761 + 88172645463325252) & 0xffffffffffffffff

    def below(self, n):
        self.x = (self.x * 6364136223846793005 + 1442695040888963407) & 0xffffffffffffffff
        return (self.x >> 33) % n

    def pick(self, items):
        return items[self.below(len(items))]

    def chance(self, percent):
        return self.below(100) < percent


class Program:
    def __init__(self, seed):
        self.r = Rng(seed)
        r = self.r
        # The names are such that ## of two of them, or of one and a digit, is often a third: what ## makes
        # must be looked at as a name of its own, whatever the names it was made of had been through.
        names = ['A', 'B', 'AB', 'BA', 'A1', 'B1', 'AA', 'C']
        self.macros = []                # (name, None for an object | number of parameters, variable arguments too)
        for i in range(3 + r.below(4)):
            name = names.pop(r.below(len(names)))
            if r.chance(45):
                self.macros.append((name, None, False))
            else:
                self.macros.append((name, r.below(3), r.chance(15)))

    def word(self, params):
        r = self.r
        k = r.below(100)
        if params and k < 30:
            return r.pick(params)
        if k < 70:
            return r.pick(self.macros)[0]
        return r.pick(['a', 'x1', '1', '2', 'A', 'B'])

    def half(self, params):
        """one side of a ##: short, so that the whole is often a macro's name, and now and then nothing"""
        r = self.r
        k = r.below(100)
        if params and k < 20:
            return r.pick(params)
        if k < 30:
            return ''
        if k < 55:
            return r.pick(self.macros)[0]
        return r.pick(['A', 'B', '1', 'A', 'B', 'a'])

    def args(self, params, depth, n, more):
        r = self.r
        out = [self.seq(params, depth + 1, 1 + r.below(2)) if r.chance(85) else '' for _ in range(n)]
        if more:
            out += [self.word(params) for _ in range(r.below(3))]
        return ', '.join(out)

    def call(self, params, depth):
        r = self.r
        name, n, more = r.pick([m for m in self.macros if m[1] is not None] or [('ID', 1, False)])
        style = r.below(100)
        if style < 12:
            return name                                           # the name alone: no call
        text = '(' + self.args(params, depth, n, more) + ')'
        if style < 28:
            return 'LATER(%s) %s' % (name, text)                  # a call the next scan makes
        if style < 40:
            return 'LATER2(%s) %s' % (name, text)                 # and one the scan after that makes
        if style < 46:
            return name + ' E ' + text
        return name + text

    def atom(self, params, depth):
        r = self.r
        k = r.below(100)
        if depth > 1:
            return self.word(params)
        if k < 30:
            return self.word(params)
        if k < 62:
            return self.call(params, depth)
        if k < 72:
            return '%s(%s)' % (r.pick(['ID', 'ID', 'ID2', 'ID3']), self.seq(params, depth + 1, 1 + r.below(3)))
        if k < 80:
            return '%s(%s, %s)' % (r.pick(['CAT', 'XCAT', 'XCAT']), self.half(params), self.half(params))
        if k < 84:
            return '%s(%s)' % (r.pick(['STR', 'XSTR', 'XSTR']), self.seq(params, depth + 1, 1 + r.below(2)))
        if k < 88:
            return '(' + self.seq(params, depth + 1, 1 + r.below(2)) + ')'
        if k < 92 and params:
            return '#' + r.pick(params)
        if k < 96:
            return (self.half(params) or 'A') + ' ## ' + (self.half(params) or '1')
        return r.pick(['+', '-', ';', '[', ']', '!'])

    def seq(self, params, depth, n):
        return ' '.join(self.atom(params, depth) for _ in range(n))

    def text(self):
        r = self.r
        lines = [HEAD]
        for name, n, more in self.macros:
            if n is None:
                lines.append('#define %s %s\n' % (name, self.seq([], 0, r.below(4))))
            else:
                params = ['p%d' % i for i in range(n)]
                listed = params + (['...'] if more else [])
                body = self.seq(params + (['__VA_ARGS__'] if more else []), 0, r.below(4))
                lines.append('#define %s(%s) %s\n' % (name, ', '.join(listed), body))
        for _ in range(3 + r.below(4)):
            use = self.seq([], 0, 1 + r.below(2))
            again = r.below(100)
            if again < 25:
                use = 'ID(%s)' % use
            elif again < 40:
                use = 'ID3(%s)' % use
            elif again < 50:
                use = 'ID3(ID3(%s))' % use
            lines.append(use + '\n')
        return ''.join(lines)


def run(argv, text):
    """one program through one tool, under the guard where there is one; (124, '', ...) when it got no answer"""
    if os.path.exists(CAPPED):
        argv = [sys.executable, CAPPED, '--mem-gb', '4', '--seconds', '20', '--'] + argv
    p = subprocess.Popen(argv, cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                         start_new_session=True)
    try:
        out, err = p.communicate(text.encode(), timeout=60)
    except subprocess.TimeoutExpired:           # without the guard: the whole group goes, nothing is left behind
        try:
            os.killpg(p.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        p.communicate()
        return 124, '', 'it did not end in 60 seconds'
    return p.returncode, out.decode('latin-1'), err.decode('latin-1')


def is_clang(cc):
    try:
        p = subprocess.run([cc, '--version'], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    except OSError:
        return False
    return p.returncode == 0 and b'clang' in p.stdout


def by_compiler(cc, text):
    return run([cc, '-E', '-P', '-x', 'c', '-std=c99', '-undef', '-'], text)


def read_kept():
    kept = {}
    with open(KEPT, encoding='latin-1') as f:
        parts = re.split(r'(?m)^== (\d+)\n', f.read())
    for i in range(1, len(parts), 2):
        kept[int(parts[i])] = parts[i + 1]
    return kept


def keep(cc, cpp):
    taken = long = ended = 0
    with open(KEPT, 'w', encoding='latin-1') as f:
        f.write('What clang made of the programs tests/host/cpp/puzzles.py makes from these numbers (--keep writes this file).\n')
        for seed in range(PROGRAMS):
            text = Program(seed).text()
            code, out, err = run([cpp, '-P', '-'], text)        # first cpp, which cannot run away
            if code != 0 or len(out) > 8000:
                long += 1
                continue
            code, out, err = by_compiler(cc, text)
            if code in ENDED:
                ended += 1
            elif code == 0 and not err and len(out) < 2000 and '\n== ' not in out:
                f.write('== %d\n%s' % (seed, out if out.endswith('\n') else out + '\n'))
                taken += 1
    print('cpp puzzles: %d of %d programs kept with the text of %s (%d not given to it: cpp refuses them or makes a long '
          'text of them; the guard ended %d of its runs)' % (taken, PROGRAMS, cc, long, ended))


def main(argv):
    also = None
    keeping = False
    if len(argv) > 1 and argv[1] == '--keep':
        keeping = True
        argv = argv[:1] + argv[2:]
    if len(argv) > 2 and argv[1] == '--also':
        also = argv[2]
        argv = argv[:1] + argv[3:]
    if len(argv) != 2:
        print(__doc__)
        return 2
    cpp = os.path.abspath(argv[1])
    clang = 'clang' if is_clang('clang') else 'cc' if is_clang('cc') else None
    if keeping:
        if not clang:
            print('cpp puzzles: --keep needs clang')
            return 2
        keep(clang, cpp)

    kept = read_kept()
    wrong = stale = other = ntokens = ended = 0
    for seed in sorted(kept):
        text = Program(seed).text()
        want = TOKEN.findall(kept[seed])
        code, out, err = run([cpp, '-P', '-'], text)
        got = TOKEN.findall(out)
        if code != 0 or err or got != want:
            wrong += 1
            if wrong <= 5:
                i = 0
                while i < len(got) and i < len(want) and got[i] == want[i]:
                    i += 1
                print('FAIL program %d (status %d): token %d differs\n    clang: ... %s\n    cpp:   ... %s\n%s'
                      % (seed, code, i, ' '.join(want[max(0, i - 6):i + 8]), ' '.join(got[max(0, i - 6):i + 8]), err[:300]))
        else:
            ntokens += len(got)
        if clang:
            c = by_compiler(clang, text)
            if c[0] in ENDED:
                ended += 1
            elif c[0] != 0 or TOKEN.findall(c[1]) != want:
                stale += 1
        if also:
            c = by_compiler(also, text)
            if c[0] in ENDED:
                ended += 1
            elif c[0] != 0 or TOKEN.findall(c[1]) != want:
                other += 1
    said = 'cpp puzzles: %d programs, %d tokens the same as clang made of them, %d wrong' % (len(kept), ntokens, wrong)
    if clang:
        said += '; the clang here makes the same of %d' % (len(kept) - stale - (ended if not also else 0))
    if also:
        said += '; %s makes the same of %d' % (also, len(kept) - other)
    if ended:
        said += '; the guard ended %d runs of a compiler, which are not counted' % ended
    print(said)
    if stale:
        print('FAIL: the kept text is not what the clang here makes of %d programs (--keep writes it anew)' % stale)
    if len(kept) < 100:
        print('FAIL: too few programs are kept')
        return 1
    return 1 if wrong or stale else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
