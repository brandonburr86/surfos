#!/usr/bin/env python3
"""Is a program linked by SurfOS's ld (user/cc/ld/) the program GNU's ld links from the same objects?

    python3 tests/host/ld/elfcmp.py GNU-PROGRAM TC-PROGRAM [--commons]

11/22/26 (the C toolchain, track ld). The two files are read here, with a reader of this file's own that shares
nothing with the linker's C, and held against each other:

  - the entry point;
  - every section a program loads: its name, address, size, kind (bytes or zeroes), rights, its bytes, the
    place in the file its header gives (sh_offset), for a section of zeroes too, and its alignment (sh_addralign);
  - every program header: address, sizes in the file and in memory, rights, its alignment and its place in the
    file (p_offset), which for a header with no bytes in the file is GNU's too; and in the linker's file, that each one's place in
    the file is its address modulo a page;
  - every symbol GNU's ld placed (functions, objects, labels; local and global): the same name has the same
    address, size, type, binding and section. Local names can repeat (two files' static functions), so the
    symbols are compared as a multiset;
  - the order of the local symbols in the table, which is the objects' and their own order in both linkers.

What is not compared: debug sections (this linker carries none over), symbols of sections (GNU's ld keeps some;
they name nothing), and the order of the shared symbols against GNU's: GNU's ld writes them in the order of its
hash table, which no rule seen from outside gives. This linker's order is the order in which the inputs first
name each symbol, and tests/host/test_ld.c holds that with programs whose order is written down.

GNU's ld joins equal strings of sections marked for merging (.rodata.str1.1); this linker places them as they
are. tests/host/ld/tcld.py and mkfix.sh therefore give GNU's ld copies of the objects with those marks taken off
(objcopy), and this linker the objects as they are: the two programs must then be the same, byte for byte.

--commons: the objects have common symbols, which GNU's ld places in an order of its own (its hash table's).
Then .bss must be where GNU's is and hold GNU's symbols with their sizes, but each may be elsewhere inside it, so
.bss may be longer or shorter, and the sections' bytes, which hold those addresses, are not compared.

Exit status 0 when they agree, 1 with each difference on a line when not, 2 for a file that is no ELF32 program.
"""
import struct
import sys

SHT_NOBITS, SHT_SYMTAB = 8, 2
SHF_WRITE, SHF_ALLOC, SHF_EXEC = 1, 2, 4
PT_LOAD = 1


class Elf:
    def __init__(self, path):
        self.path = path
        with open(path, 'rb') as f:
            self.data = d = f.read()
        if len(d) < 52 or d[:7] != b'\x7fELF\x01\x01\x01':
            raise ValueError(f'{path}: not an ELF32 little-endian file')
        (self.type, self.machine, _, self.entry, phoff, shoff, _, _, phentsize, phnum, shentsize, shnum,
         shstrndx) = struct.unpack_from('<HHIIIIIHHHHHH', d, 16)
        if self.type != 2 or self.machine != 3:
            raise ValueError(f'{path}: not a program for the i386')
        raw = [struct.unpack_from('<10I', d, shoff + i * shentsize) for i in range(shnum)]
        names = raw[shstrndx]
        self.sections = []
        for r in raw:
            name = self._str(names[4], r[0])
            self.sections.append(dict(name=name, type=r[1], flags=r[2], addr=r[3], offset=r[4], size=r[5], link=r[6],
                                      info=r[7], align=r[8], entsize=r[9]))
        self.segments = []
        for i in range(phnum):
            t, off, vaddr, _, filesz, memsz, flags, align = struct.unpack_from('<8I', d, phoff + i * phentsize)
            if t == PT_LOAD:
                self.segments.append(dict(offset=off, addr=vaddr, filesz=filesz, memsz=memsz, flags=flags, align=align))
        self.symbols = []
        for s in self.sections:
            if s['type'] != SHT_SYMTAB:
                continue
            strs = self.sections[s['link']]['offset']
            for i in range(1, s['size'] // 16):
                name, value, size, info, _, shndx = struct.unpack_from('<IIIBBH', d, s['offset'] + i * 16)
                self.symbols.append(dict(name=self._str(strs, name), value=value, size=size, bind=info >> 4,
                                         type=info & 15, shndx=shndx))

    def _str(self, table, off):
        end = self.data.index(b'\0', table + off)
        return self.data[table + off:end].decode('latin-1')

    def loaded(self):
        """the sections a program loads that have any size, in the file's order"""
        return [s for s in self.sections if s['flags'] & SHF_ALLOC and s['size']]

    def bytes_of(self, s):
        return b'' if s['type'] == SHT_NOBITS else self.data[s['offset']:s['offset'] + s['size']]

    def placed(self):
        """(name, address, size, type, binding, section's name) of every symbol that names a place"""
        out = []
        for y in self.symbols:
            if y['type'] > 2 or y['shndx'] == 0:        # sections' and files' symbols, and undefined ones
                continue
            sec = 'ABS' if y['shndx'] == 0xfff1 else self.sections[y['shndx']]['name'] if y['shndx'] < len(
                self.sections) else str(y['shndx'])
            out.append((y['name'], y['value'], y['size'], y['type'], y['bind'], sec))
        return out


def compare(gnu_path, tc_path, commons=False):
    """the differences, as lines; none when the two programs agree"""
    g, t = Elf(gnu_path), Elf(tc_path)
    bad = []
    if g.entry != t.entry:
        bad.append(f'entry: GNU 0x{g.entry:x}, ours 0x{t.entry:x}')

    gs, ts = g.loaded(), t.loaded()
    if [s['name'] for s in gs] != [s['name'] for s in ts]:
        bad.append(f"loaded sections: GNU {[s['name'] for s in gs]}, ours {[s['name'] for s in ts]}")
    for a, b in zip(gs, ts):
        if a['name'] != b['name']:
            continue
        rights = SHF_WRITE | SHF_ALLOC | SHF_EXEC
        for key in ('addr', 'size', 'offset', 'align'):
            if a[key] != b[key] and not (commons and key == 'size' and a['name'] == '.bss'):
                bad.append(f"{a['name']}: {key} GNU 0x{a[key]:x}, ours 0x{b[key]:x}")
        if (a['type'] == SHT_NOBITS) != (b['type'] == SHT_NOBITS):
            bad.append(f"{a['name']}: GNU type {a['type']}, ours {b['type']}")
        if a['flags'] & rights != b['flags'] & rights:
            bad.append(f"{a['name']}: flags GNU 0x{a['flags']:x}, ours 0x{b['flags']:x}")
        x, y = g.bytes_of(a), t.bytes_of(b)
        if x != y and not commons:
            at = next((i for i in range(min(len(x), len(y))) if x[i] != y[i]), min(len(x), len(y)))
            bad.append(f"{a['name']}: the bytes differ from 0x{a['addr'] + at:x} on "
                       f"(GNU {x[at:at + 8].hex()}, ours {y[at:at + 8].hex()})")

    key = lambda s: (s['addr'], s['filesz'], 0 if commons else s['memsz'], s['flags'], s['offset'], s['align'])
    if [key(s) for s in g.segments] != [key(s) for s in t.segments]:
        show = lambda e: [f"0x{s['addr']:x}+0x{s['filesz']:x}/0x{s['memsz']:x} {s['flags']} at 0x{s['offset']:x} align 0x{s['align']:x}"
                          for s in e.segments]
        bad.append(f'program headers: GNU {show(g)}, ours {show(t)}')
    for s in t.segments:
        if (s['offset'] - s['addr']) % 4096:
            bad.append(f"program header at 0x{s['addr']:x}: its place in the file, 0x{s['offset']:x}, is not its "
                       'address modulo a page')

    local = lambda e: [(n, v, size, typ, sec) for n, v, size, typ, bind, sec in e.placed() if bind == 0]
    gl, tl = local(g), local(t)
    if gl != tl and sorted(gl) == sorted(tl):           # (when they are not the same symbols, that is said below)
        at = next(i for i in range(len(gl)) if gl[i] != tl[i])
        bad.append(f"local symbols: the same, in another order from number {at} on (GNU {gl[at][0]}, ours {tl[at][0]})")

    gp, tp = sorted(g.placed()), sorted(t.placed())
    if commons:                                         # a place inside .bss may differ: the address is left out
        loose = lambda e: sorted((n, 0 if sec == '.bss' else v, size, typ, bind, sec) for n, v, size, typ, bind, sec in e)
        gp, tp = loose(gp), loose(tp)
    if gp != tp:
        only_g = [x for x in gp if x not in tp]
        only_t = [x for x in tp if x not in gp]
        for n, v, size, typ, bind, sec in only_g[:12]:
            bad.append(f'symbol {n}: GNU has it at 0x{v:x} size {size} type {typ} binding {bind} in {sec}')
        for n, v, size, typ, bind, sec in only_t[:12]:
            bad.append(f'symbol {n}: ours has it at 0x{v:x} size {size} type {typ} binding {bind} in {sec}')
        if len(only_g) + len(only_t) > 24:
            bad.append(f'... and {len(only_g) + len(only_t) - 24} more symbols')
        if not only_g and not only_t:
            bad.append('symbols: the same set, in different numbers')
    return bad


def main(argv):
    args = [a for a in argv[1:] if not a.startswith('--')]
    if len(args) != 2:
        print(__doc__.split('\n\n')[1], file=sys.stderr)
        return 2
    try:
        bad = compare(args[0], args[1], commons='--commons' in argv)
    except (ValueError, OSError, struct.error, IndexError) as e:
        print(f'elfcmp: {e}', file=sys.stderr)
        return 2
    for line in bad:
        print(f'{args[1]}: {line}')
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
