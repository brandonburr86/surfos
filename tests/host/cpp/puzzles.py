#!/usr/bin/env python3
"""Generated puzzles of macro replacement, against clang's text (11/22/26, the C toolchain, track cpp).

    python3 tests/host/cpp/puzzles.py build/O0/host/tc/cpp           status 1 when any differs
    python3 tests/host/cpp/puzzles.py --keep CPP                     only write kept/puzzles.clang anew (needs clang)
    python3 tests/host/cpp/puzzles.py --also gcc CPP                 and say how another compiler's text compares

Where the standard leaves open which names are replaced again when a text is scanned a second time, SurfOS's cpp
does as GCC and clang do (user/cc/cpp/macro.c says how). This holds it to that on programs made for the purpose:
macros that name themselves and each other, calls put off to a later scan by a macro that is empty, # and ##
on what comes, the same text scanned once, twice and three times. The programs are made here from a number, the
same on every machine (no library's random numbers), and what clang made of each is kept in
tests/host/cpp/kept/puzzles.clang; a program that clang refuses or warns about, or whose text is long, is not kept. cpp must write the
same tokens for every kept program, with or without a clang; where there is one, the kept text is held to it too,
so that it stays true. One program at a time: nothing here runs side by side.

Three kinds of program are made. The first (numbers from 0) is the mix above. The second (from 10000; 11/26/26,
the third review) has replacement lists whose parentheses do not match: a list ends in a call it does not close,
or closes one that another list opened, and the text supplies the ) that are missing, so that calls begin inside
a replacement and end after it. The third (from 20000) makes strings of calls whose arguments are empty, with
something after them: where the white space of an argument that came to nothing ends up.

A program made here is small (seven macros of three things at most, nothing nested deeper than two calls), but
macros that name each other can still grow without end when scanned. So no compiler is given a program before
cpp itself, which has a budget, has made a short text of it, and on a machine that has the team's guard
(../06-gates/tools/capped.py) cpp and clang both run under it: fifty programs to one run of the guard (4 GB and
300 seconds for the fifty, 20 seconds a program), and when the guard ends that, each of the fifty by itself (4
GB, 20 seconds). A run that is ended is an input without an answer, which is counted and left out, never a
difference.
"""
import json
import os
import re
import signal
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
KEPT = os.path.join(ROOT, 'tests', 'host', 'cpp', 'kept', 'puzzles.clang')
PROGRAMS = 900          # the numbers tried when the text is kept; those clang takes without a word are the test
OPEN, N_OPEN = 10000, 700           # the second kind's numbers: lists whose parentheses do not match
STRINGS, N_STRINGS = 20000, 300     # the third kind's: strings of calls with empty arguments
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
        self.kind = 2 if seed >= STRINGS else 1 if seed >= OPEN else 0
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

    def open_end(self, params):
        """the end of a list whose parentheses do not match: a ) too many, or a call that is not closed"""
        r = self.r
        if r.chance(50):
            return ' )'
        # a macro that takes one argument or any number, or two with the comma written: the ) may come from anywhere
        name, n = r.pick([(m[0], m[1]) for m in self.macros if m[1] in (1, 2)] +
                         [('ID', 1), ('ID', 1), ('ID2', 1), ('ID3', 1), ('CAT', 2), ('STR', 1)])
        text = ' %s(' % name
        if n == 2:
            text += self.half(params) + ','
        if r.chance(75):
            text += ' ' + (r.pick(self.macros)[0] if r.chance(60) else self.word(params))
        if r.chance(25):                         # and a whole call after it, of the simplest kind
            ones = [m[0] for m in self.macros if m[1] == 1]
            text += ' %s (%s)' % (r.pick(ones + ['ID']), r.pick(['1', 'a', 'x1']))
        return text

    def open_use(self):
        """a line of the text for such lists: names and plain calls, never inside another call's arguments (an
        argument is looked at by itself, where what a list leaves open can only be an error), then some )"""
        r = self.r
        parts = []
        for _ in range(1 + r.below(2)):
            name, n, _ = r.pick(self.macros)
            if n is None or r.chance(25):
                parts.append(name)
            else:
                parts.append('%s(%s)' % (name, ', '.join(r.pick(['1', 'a', 'x1', '']) for _ in range(n))))
        return ' '.join(parts) + ' )' * (1 + r.below(5))

    def open_text(self):
        """the second kind. Often two of its lists are a pair: one opens a call on the other's name, and the
        other names the first and closes, so that the first is met again inside its own call's argument"""
        r = self.r
        lines = [HEAD]
        bodies = {}
        if r.chance(60):
            (x, _, _), (y, n, _) = self.macros[0], self.macros[1]
            self.macros[0] = (x, None, False)
            if n is not None:
                n = 1
                self.macros[1] = (y, 1, False)
            other = y if n is None else '%s (%s)' % (y, r.pick(['1', 'a']))
            bodies[x] = (self.word([]) + ' ' if r.chance(25) else '') + r.pick(['ID(', 'ID(', 'ID2(', 'ID3(', 'CAT(,', 'CAT(, z']) + ' ' + other
            bodies[y] = (self.word([]) + ' ' if r.chance(25) else '') + x + ' )' + (' ' + self.word([]) if r.chance(20) else '')
        for name, n, _ in self.macros:
            params = [] if n is None else ['p%d' % i for i in range(n)]
            body = bodies.get(name)
            if body is None:
                body = ' '.join(self.word(params) for _ in range(r.below(3))) + (self.open_end(params) if r.chance(65) else '')
            lines.append('#define %s%s %s\n' % (name, '' if n is None else '(%s)' % ', '.join(params), body))
        for _ in range(3 + r.below(4)):
            lines.append(self.open_use() + '\n')
        lines.append(') ) ) ) ) ) ) )\n')                # whatever is still open ends here
        return ''.join(lines)

    def strings(self):
        """the third kind: every macro takes arguments and often ends in one; the text makes strings of calls"""
        r = self.r
        lines = [HEAD]
        funcs = []
        for name, _, _ in self.macros:
            n = 1 + r.below(2)
            params = ['p%d' % i for i in range(n)]
            parts = [r.pick(params + ['a', 'x1', '+', '1']) for _ in range(r.below(3))]
            k = r.below(100)
            if k < 55:
                parts.append(r.pick(params))
            elif k < 80 and n == 2:
                parts.append('p0 ## p1')
            lines.append('#define %s(%s) %s\n' % (name, ', '.join(params), ' '.join(parts)))
            funcs.append((name, n))
        for _ in range(4 + r.below(4)):
            out = ''
            for _ in range(1 + r.below(3)):
                k = r.below(100)
                if k < 65:
                    name, n = r.pick(funcs)
                    inner, m = r.pick(funcs)
                    args = [r.pick(['', '', '', 'a', 'b c', '%s(%s)' % (inner, ',' * (m - 1))]) for _ in range(n)]
                    piece = '%s(%s)' % (name, ','.join(args))
                elif k < 85:
                    piece = r.pick(['+', '-', '[', ']', '<', '>'])
                else:
                    piece = r.pick(['a', 'b'])
                out += piece + ('' if r.chance(70) else ' ')
            lines.append(r.pick(['XSTR(%s)', 'XSTR(%s)', 'XSTR((%s))', 'XSTR([%s])', 'XSTR(-%s-)', 'XSTR(ID(%s))']) % out + '\n')
        return ''.join(lines)

    def text(self):
        r = self.r
        if self.kind == 2:
            return self.strings()
        if self.kind == 1:
            return self.open_text()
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


def inner():
    """--inner, under the guard: the programs on standard input through one tool, one after the other"""
    job = json.load(sys.stdin)
    done = []
    for text in job['texts']:
        p = subprocess.Popen(job['argv'], cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        try:
            out, err = p.communicate(text.encode(), timeout=20)
            done.append([p.returncode, out.decode('latin-1'), err.decode('latin-1')])
        except subprocess.TimeoutExpired:
            p.kill()
            p.communicate()
            done.append([124, '', 'it did not end in 20 seconds'])
    json.dump(done, sys.stdout)
    return 0


def run_all(argv, texts):
    """every program through one tool: [(status, text, messages)], in fifties under the guard where there is one"""
    if not os.path.exists(CAPPED):
        return [run(argv, text) for text in texts]
    done = []
    for i in range(0, len(texts), 50):
        some = texts[i:i + 50]
        p = subprocess.run([sys.executable, CAPPED, '--mem-gb', '4', '--seconds', '300', '--', sys.executable,
                            os.path.abspath(__file__), '--inner'], input=json.dumps({'argv': argv, 'texts': some}).encode(),
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if p.returncode == 0:
            done += [tuple(x) for x in json.loads(p.stdout.decode('latin-1'))]
        else:                                   # the guard ended the fifty: each by itself says which one it was
            done += [run(argv, text) for text in some]
    return done


def compiler(cc):
    return [cc, '-E', '-P', '-x', 'c', '-std=c99', '-undef', '-']


def is_clang(cc):
    try:
        p = subprocess.run([cc, '--version'], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    except OSError:
        return False
    return p.returncode == 0 and b'clang' in p.stdout


def read_kept():
    kept = {}
    with open(KEPT, encoding='latin-1') as f:
        parts = re.split(r'(?m)^== (\d+)\n', f.read())
    for i in range(1, len(parts), 2):
        kept[int(parts[i])] = parts[i + 1]
    return kept


def keep(cc, cpp):
    taken = ended = 0
    seeds = list(range(PROGRAMS)) + list(range(OPEN, OPEN + N_OPEN)) + list(range(STRINGS, STRINGS + N_STRINGS))
    texts = [Program(seed).text() for seed in seeds]
    mine = run_all([cpp, '-P', '-'], texts)                     # first cpp, which cannot run away
    short = [i for i in range(len(seeds)) if mine[i][0] == 0 and len(mine[i][1]) <= 8000]
    theirs = run_all(compiler(cc), [texts[i] for i in short])
    with open(KEPT, 'w', encoding='latin-1') as f:
        f.write('What clang made of the programs tests/host/cpp/puzzles.py makes from these numbers (--keep writes this file).\n')
        for i, (code, out, err) in zip(short, theirs):
            if code in ENDED:
                ended += 1
            elif code == 0 and not err and len(out) < 2000 and '\n== ' not in out:
                f.write('== %d\n%s' % (seeds[i], out if out.endswith('\n') else out + '\n'))
                taken += 1
    print('cpp puzzles: %d of %d programs kept with the text of %s (%d not given to it: cpp refuses them or makes a long '
          'text of them; the guard ended %d of its runs)' % (taken, len(seeds), cc, len(seeds) - len(short), ended))


def main(argv):
    also = None
    keeping = False
    if len(argv) == 2 and argv[1] == '--inner':
        return inner()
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
        return 0                # the test is the next run, without --keep: each fits in the guard's time by itself

    kept = read_kept()
    wrong = stale = other = ntokens = ended = 0
    seeds = sorted(kept)
    texts = [Program(seed).text() for seed in seeds]
    mine = run_all([cpp, '-P', '-'], texts)
    here = run_all(compiler(clang), texts) if clang else None
    others = run_all(compiler(also), texts) if also else None
    for n, seed in enumerate(seeds):
        want = TOKEN.findall(kept[seed])
        code, out, err = mine[n]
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
            c = here[n]
            if c[0] in ENDED:
                ended += 1
            elif c[0] != 0 or TOKEN.findall(c[1]) != want:
                stale += 1
        if also:
            c = others[n]
            if c[0] in ENDED:
                ended += 1
            elif c[0] != 0 or TOKEN.findall(c[1]) != want:
                other += 1
    said = 'cpp puzzles: %d programs (%d with parentheses that do not match, %d of strings), %d tokens the same as clang made of them, %d wrong' % (
        len(kept), sum(1 for s in kept if OPEN <= s < STRINGS), sum(1 for s in kept if s >= STRINGS), ntokens, wrong)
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
