#!/usr/bin/env python3
"""Random small programs for the linker's layout, each linked by GNU's ld and by SurfOS's and held together.

    python3 tests/host/ld/layouts.py TC-LD FIRST COUNT      (where GNU's as and ld for the i386 are: the Docker image)

11/22/26 (the C toolchain, track ld; the review's round). user/cc/ld/output.c holds user/user.ld's layout in code,
with the rules GNU's ld was found to follow where the script does not say: empty sections, sections of names of
their own, alignments, program headers. The kept fixtures hold each rule once. This makes programs nobody thought
of: one to three objects in assembly, each with up to eight sections drawn from the names user.ld knows, names it
does not, and names it throws away, of sizes from 0 to 5000 and alignments from 1 to 65536, with a global symbol
in each and words that refer to symbols of other sections; the first object has _start. Each is linked with and
without --gc-sections by both linkers, and elfcmp.py compares: addresses, bytes, places in the file, program
headers with their alignment, every symbol.
oracle.py runs seeds 1 to 100 wherever GNU's tools are (make unittest in the image).

One thing is kept out on purpose: a section of zeroes (@nobits) is never empty here. With --gc-sections GNU's ld
sometimes keeps an empty .bss, and an empty program header for it, when a symbol of an empty aligned .bss input is
referred to; SurfOS's ld leaves the section out and gives the symbol the same address in a neighbouring section
(the account says so). The fixtures pad-a and pad-b hold what GNU's ld does with such a section without
--gc-sections.

Half of the programs have one common symbol (11/30/26), which the first object refers to from the section the
entry is in, or which nothing refers to: under --gc-sections GNU's ld gives the first its room and leaves the
second out. One a program and no more, since two would be placed in the order of GNU's hash table.

The numbers come from a generator of this file's own, so a seed is the same program under every Python.
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))

# (name, flags, type): what user.ld places, sections of names of their own of every kind, what user.ld throws away
POOL = [('.text', 'ax', 'progbits'), ('.text.a', 'ax', 'progbits'), ('.text.startup', 'ax', 'progbits'),
        ('.text.unlikely', 'ax', 'progbits'), ('.rodata', 'a', 'progbits'), ('.rodata.x', 'a', 'progbits'),
        ('.data', 'aw', 'progbits'), ('.data.y', 'aw', 'progbits'), ('.bss', 'aw', 'nobits'), ('.bss.z', 'aw', 'nobits'),
        ('mycode', 'ax', 'progbits'), ('.init', 'ax', 'progbits'), ('myro', 'a', 'progbits'), ('myrw', 'aw', 'progbits'),
        ('.init_array', 'aw', 'progbits'), ('mybss', 'aw', 'nobits'), ('.data.rel.ro', 'aw', 'progbits'),
        ('.rodata.cst4', 'a', 'progbits'), ('.textfoo', 'ax', 'progbits'), ('.datafoo', 'aw', 'progbits'),
        ('rozero', 'a', 'nobits'), ('wcode', 'awx', 'progbits'),
        ('.eh_frame', 'a', 'progbits'), ('.note.x', 'a', 'note'), ('.comment', '', 'progbits')]
THROWN = ('.eh_frame', '.note.x', '.comment')
USUAL = 10                                      # the first ten are user.ld's own names


class Numbers:
    """xorshift32 (Marsaglia): the same numbers everywhere"""

    def __init__(self, seed):
        self.x = (seed * 2654435761 + 1) & 0xffffffff or 1

    def next(self):
        x = self.x
        x ^= (x << 13) & 0xffffffff
        x ^= x >> 17
        x ^= (x << 5) & 0xffffffff
        self.x = x
        return x

    def below(self, n):
        return self.next() % n

    def pick(self, items):
        return items[self.below(len(items))]

    def chance(self, percent):
        return self.below(100) < percent


def generate(seed, folder):
    """the program of that seed as assembly files in folder; their names"""
    r = Numbers(seed)
    c = Numbers(seed * 7919 + 13)                   # the common symbol's numbers: the programs' other parts stay
    common = c.below(4)                             # 2: one that is referred to; 3: one that nothing refers to
    common_size, common_align = c.pick([1, 4, 24, 4096]), c.pick([1, 4, 16, 64])
    objects, symbols = [], []
    for o in range(1 + r.below(3)):
        sections = []
        for k in range(1 + r.below(8)):
            name, flags, kind = r.pick(POOL[:USUAL]) if r.chance(50) else r.pick(POOL)
            size = r.pick([0, 0, 1, 2, 3, 4, 5, 7, 8, 13, 16, 31, 100, 4096, 5000])
            if kind == 'nobits' and not size:
                size = r.pick([1, 4, 24])
            align = r.pick([1, 1, 2, 4, 4, 8, 16, 32, 64, 4096]) if r.chance(90) else r.pick([8192, 65536])
            symbol = f's{o}_{k}'
            sections.append((name, flags, kind, size, align, symbol, r.chance(30)))
            if name not in THROWN:
                symbols.append(symbol)
        objects.append(sections)
    names = []
    for o, sections in enumerate(objects):
        out = []
        if o == 0:
            where = r.pick(['.text', '.text', '.text.startup', 'mycode', '.text.entry'])
            out.append(f'    .section {where},"ax",@progbits\n    .globl _start\n_start:\n    movl $1, %eax\n'
                       '    movl $7, %ebx\n    int $0x80\n')
            for symbol in symbols:
                if r.chance(50):
                    out.append(f'    .long {symbol}\n')
            if common == 2:
                out.append('    .long cm\n')
            if common >= 2:
                out.append(f'    .comm cm,{common_size},{common_align}\n')
        for name, flags, kind, size, align, symbol, end in sections:
            out.append(f'    .section {name},"{flags}",@{kind}\n    .balign {align}\n    .globl {symbol}\n{symbol}:\n')
            if kind == 'nobits':
                out.append(f'    .space {size}\n')
            else:
                left = size
                if 'x' not in flags and kind == 'progbits' and left >= 4 and name != '.comment' and r.chance(60):
                    out.append(f'    .long {r.pick(symbols)} + {r.below(13) - 3}\n')
                    left -= 4
                if left:
                    out.append(f'    .fill {left}, 1, {1 + r.below(255)}\n')
            if end:
                out.append(f'    .globl {symbol}_end\n{symbol}_end:\n')
        names.append(f'o{o}.S')
        with open(os.path.join(folder, names[-1]), 'w') as f:
            f.write(''.join(out))
    return names


def compare(tc_ld, seed, folder, script):
    """the seed's program by both linkers, with and without --gc-sections: the differences, as lines"""
    sys.path.insert(0, HERE)
    import elfcmp
    bad, objects = [], []
    for name in generate(seed, folder):
        obj = os.path.join(folder, name[:-2] + '.o')
        p = subprocess.run(['as', '--32', '-o', obj, os.path.join(folder, name)], stderr=subprocess.PIPE)
        if p.returncode:
            return [f'seed {seed}: as: {p.stderr.decode()[:200]}']
        objects.append(obj)
    for mode in ([], ['--gc-sections']):
        gnu, ours = os.path.join(folder, 'gnu.out'), os.path.join(folder, 'tc.out')
        g = subprocess.run(['ld', '-m', 'elf_i386', '-nostdlib', '-T', script] + mode + ['-o', gnu] + objects,
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        t = subprocess.run([tc_ld] + mode + ['-o', ours] + objects, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        what = f"seed {seed}{' --gc-sections' if mode else ''}"
        if g.returncode and t.returncode:
            continue
        if g.returncode or t.returncode:
            bad.append(f"{what}: GNU's ld status {g.returncode}, ours {t.returncode}: "
                       f"{(g.stderr if g.returncode else t.stderr).decode()[:200]}")
            continue
        bad += [f'{what}: {line}' for line in elfcmp.compare(gnu, ours)[:4]]
    return bad


def main(argv):
    import shutil
    import tempfile
    if len(argv) != 4:
        print(__doc__.split('\n\n')[1], file=sys.stderr)
        return 2
    first, count, bad = int(argv[2]), int(argv[3]), []
    tmp = tempfile.mkdtemp(prefix='tc-ld-layouts-')
    try:
        for seed in range(first, first + count):
            bad += compare(os.path.abspath(argv[1]), seed, tmp, os.path.join('user', 'user.ld'))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    for line in bad:
        print(line)
    print(f'layouts.py: seeds {first} to {first + count - 1}: {len(bad)} differences')
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
