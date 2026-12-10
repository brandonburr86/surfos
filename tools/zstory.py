#!/usr/bin/env python3
"""A small Z-code assembler and the stories it makes (12/10/26, the games pack's Text Adventure, user/wstory/).

The Text Adventure plays story files for the Z-machine; none of the published ones may ship with SurfOS, so this
makes original ones: "The Tide Pool", a short story written for SurfOS, in version 3 (with the status line the
interpreter draws) and version 5 (its own status line in the upper window, undo), and "zops", a version 5 story that
only runs instructions and prints what they gave, for the interpreter's host test (tests/host/test_wstory.c).

The formats are "The Z-Machine Standards Document" 1.1's: the header (section 11), text (3), objects (12), the
dictionary (13) and the instructions' encoding (4, and the opcode tables of 14). The assembler is this file's own
and small: routines of instructions with labels, named strings, objects, globals, arrays and a dictionary; every
branch takes the two-byte form unless it returns true or false, so a routine's size never depends on where its
labels fall.

    python3 tools/zstory.py OUTDIR            # writes tidepool.z3, tidepool.z5 and zops.z5 into OUTDIR
    python3 tools/zstory.py --check FILE...   # 0 when each FILE is exactly what this makes (rootfs/share/stories)
"""
import os
import sys

A0 = "abcdefghijklmnopqrstuvwxyz"
A1 = A0.upper()
A2 = "\n0123456789.,!?_#'\"/\\-:()"        # z-chars 7 to 31 of alphabet 2 (6 is the ten-bit escape), versions 2 on


def zchars(s):
    out = []
    for ch in s:
        if ch == " ":
            out.append(0)
        elif ch in A0:
            out.append(6 + A0.index(ch))
        elif ch in A1:
            out += [4, 6 + A1.index(ch)]
        elif ch in A2:
            out += [5, 7 + A2.index(ch)]
        else:
            c = ord(ch)
            if not 32 <= c <= 126:
                raise ValueError("not ASCII: %r" % ch)
            out += [5, 6, c >> 5, c & 31]
    return out


def zstring(s):
    zc = zchars(s)
    while len(zc) % 3 or not zc:
        zc.append(5)
    out = bytearray()
    for i in range(0, len(zc), 3):
        w = zc[i] << 10 | zc[i + 1] << 5 | zc[i + 2]
        if i + 3 == len(zc):
            w |= 0x8000
        out += bytes([w >> 8, w & 255])
    return bytes(out)


def dict_key(word, version):
    n = 6 if version <= 3 else 9
    zc = zchars(word.lower())[:n]
    while len(zc) < n:
        zc.append(5)
    out = bytearray()
    for i in range(0, n, 3):
        w = zc[i] << 10 | zc[i + 1] << 5 | zc[i + 2]
        if i + 3 == n:
            w |= 0x8000
        out += bytes([w >> 8, w & 255])
    return bytes(out)


# name: (form, number, stores, branches, has text)
OPS = {}
for _n, _x in enumerate("je jl jg dec_chk inc_chk jin test or and test_attr set_attr clear_attr store insert_obj loadw "
                        "loadb get_prop get_prop_addr get_next_prop add sub mul div mod call_2s call_2n set_colour "
                        "throw".split(), 1):
    OPS[_x] = ("2", _n, _x in ("or and loadw loadb get_prop get_prop_addr get_next_prop add sub mul div mod "
                               "call_2s").split(),
               _x in "je jl jg dec_chk inc_chk jin test test_attr".split(), False)
for _n, _x in enumerate("jz get_sibling get_child get_parent get_prop_len inc dec print_addr call_1s remove_obj "
                        "print_obj ret jump print_paddr load call_1n".split()):
    OPS[_x] = ("1", _n, _x in "get_sibling get_child get_parent get_prop_len call_1s load".split(),
               _x in "jz get_sibling get_child".split(), False)
OPS["not1"] = ("1", 15, True, False, False)
for _x, _n, _s, _b, _t in [("rtrue", 0, 0, 0, 0), ("rfalse", 1, 0, 0, 0), ("print", 2, 0, 0, 1),
                           ("print_ret", 3, 0, 0, 1), ("nop", 4, 0, 0, 0), ("save3", 5, 0, 1, 0),
                           ("restore3", 6, 0, 1, 0), ("restart", 7, 0, 0, 0), ("ret_popped", 8, 0, 0, 0),
                           ("pop", 9, 0, 0, 0), ("catch", 9, 1, 0, 0), ("quit", 10, 0, 0, 0),
                           ("new_line", 11, 0, 0, 0), ("show_status", 12, 0, 0, 0), ("verify", 13, 0, 1, 0),
                           ("piracy", 15, 0, 1, 0)]:
    OPS[_x] = ("0", _n, bool(_s), bool(_b), bool(_t))
for _n, _x in enumerate("call storew storeb put_prop read print_char print_num random push pull split_window "
                        "set_window call_vs2 erase_window erase_line set_cursor get_cursor set_text_style "
                        "buffer_mode output_stream input_stream sound_effect read_char scan_table not call_vn "
                        "call_vn2 tokenise encode_text copy_table print_table check_arg_count".split()):
    OPS[_x] = ("V", _n, _x in "call random call_vs2 read_char scan_table not".split(),
               _x in "scan_table check_arg_count".split(), False)
OPS["aread"] = ("V", 4, True, False, False)
for _x, _n, _s in [("save", 0, 1), ("restore", 1, 1), ("log_shift", 2, 1), ("art_shift", 3, 1), ("set_font", 4, 1),
                   ("save_undo", 9, 1), ("restore_undo", 10, 1), ("print_unicode", 11, 0),
                   ("check_unicode", 12, 1)]:
    OPS[_x] = ("E", _n, bool(_s), False, False)


class Ref:
    """a value known only once everything is placed: a routine's or a string's packed address, or an address"""
    def __init__(self, kind, name):
        self.kind, self.name = kind, name


def R(name):
    return Ref("routine", name)


def S(name):
    return Ref("string", name)


def A(name):
    return Ref("addr", name)


def var_number(v):
    if v == "sp":
        return 0
    if v[0] == "l":
        return int(v[1:])
    if v[0] == "g":
        return 16 + int(v[1:])
    raise ValueError(v)


class Routine:
    def __init__(self, story, name, nlocals, main=False):
        self.story, self.name, self.nlocals, self.main = story, name, nlocals, main
        self.code = bytearray()
        self.labels, self.jumps, self.fixups = {}, [], []
        if not main:
            self.code.append(nlocals)
            if story.version <= 4:
                self.code += bytes(2 * nlocals)

    def label(self, name):
        self.labels[name] = len(self.code)

    def operand(self, v):
        """its type (0 large, 1 small, 2 variable) and bytes; a Ref is left as a fixup"""
        if isinstance(v, Ref):
            self.fixups.append((len(self.code), v))
            return 0, None
        if isinstance(v, str):
            if v.startswith("&"):                   # a variable's number, for store, inc, pull ...
                return 1, bytes([var_number(v[1:])])
            return 2, bytes([var_number(v)])
        v &= 0xFFFF
        return (1, bytes([v])) if v < 256 else (0, bytes([v >> 8, v & 255]))

    def put_operands(self, ops):
        types = []
        for v in ops:
            t, b = self.operand(v)
            types.append(t)
            self.code += b if b is not None else b"\0\0"
        return types

    def op(self, name, *ops, store=None, branch=None, text=None):
        form, num, stores, branches, has_text = OPS[name]
        if stores != (store is not None) or branches != (branch is not None) or has_text != (text is not None):
            raise ValueError("%s: store, branch or text wrong" % name)
        start = len(self.code)
        if form == "2" and len(ops) == 2 and all(not isinstance(v, Ref) and (isinstance(v, str) or 0 <= v < 256)
                                                for v in ops):
            self.code.append(0)
            types = self.put_operands(ops)
            self.code[start] = (0x40 if types[0] == 2 else 0) | (0x20 if types[1] == 2 else 0) | num
        elif form in "2VE":
            if form == "E":
                self.code += bytes([0xBE, num])
            else:
                self.code.append((0xE0 if form == "V" else 0xC0) | num)
            two = form == "V" and num in (12, 26)
            at = len(self.code)
            self.code += b"\xff\xff" if two else b"\xff"
            types = self.put_operands(ops)
            # the fixups' offsets were taken after the types byte: right, as the operands follow it
            tb = [3] * (8 if two else 4)
            for i, t in enumerate(types):
                tb[i] = t
            for i in range(len(tb) // 4):
                self.code[at + i] = tb[4 * i] << 6 | tb[4 * i + 1] << 4 | tb[4 * i + 2] << 2 | tb[4 * i + 3]
        elif form == "1":
            self.code.append(0)
            types = self.put_operands(ops)
            self.code[start] = 0x80 | types[0] << 4 | num
        else:
            self.code.append(0xB0 | num)
        if store is not None:
            self.code.append(var_number(store))
        if branch is not None:
            neg = branch.startswith("~")
            target = branch.lstrip("~")
            flag = 0 if neg else 0x80
            if target in ("rtrue", "rfalse"):
                self.code.append(flag | 0x40 | (1 if target == "rtrue" else 0))
            else:
                self.jumps.append((len(self.code), target, "branch"))
                self.code += bytes([flag, 0])
        if text is not None:
            self.code += zstring(text)

    def jump(self, label):
        self.code.append(0x8C)                      # 1OP jump, a large constant
        self.jumps.append((len(self.code), label, "jump"))
        self.code += b"\0\0"

    def finish(self):
        for at, label, kind in self.jumps:
            off = self.labels[label] - (at + 2) + 2
            if kind == "branch":
                if not -8192 <= off < 8192:
                    raise ValueError("branch too far")
                self.code[at] |= (off >> 8) & 0x3F
                self.code[at + 1] = off & 255
            else:
                off &= 0xFFFF
                self.code[at], self.code[at + 1] = off >> 8, off & 255

    # shorthands
    def call(self, name, *args, store="g239"):
        self.op("call", R(name), *args, store=store)

    def text(self, s):
        self.op("print", text=s)


class Story:
    def __init__(self, version, serial):
        self.version = version
        self.serial = serial
        self.routines, self.order = {}, []
        self.strings = {}
        self.objects = []                          # (name, short, parent, attrs, props)
        self.obj_index = {}
        self.globals = {}
        self.arrays = []                           # (name, bytes, static)
        self.words = {}                            # word: data byte

    def routine(self, name, nlocals=0, main=False):
        r = Routine(self, name, nlocals, main)
        self.routines[name] = r
        self.order.append(name)
        return r

    def string(self, name, s):
        self.strings[name] = s

    def obj(self, name, short, parent=None, attrs=(), props=None):
        self.objects.append((name, short, parent, attrs, props or {}))
        self.obj_index[name] = len(self.objects)
        return len(self.objects)

    def o(self, name):
        return self.obj_index[name]

    def glob(self, n, value):
        self.globals[n] = value

    def array(self, name, data, static=False):
        self.arrays.append((name, bytes(data), static))

    def word(self, *ws):
        for w in ws:
            self.words[w] = 0

    def build(self):
        v = self.version
        mem = bytearray(64)
        sym = {}
        pending = []                               # (position, Ref, width)

        def align(n):
            while len(mem) % n:
                mem.append(0)

        # abbreviations: none used, a table of empty ones
        sym["abbrevs"] = len(mem)
        mem += bytes(2 * 96)
        # objects
        align(2)
        sym["objects"] = len(mem)
        ndef = 31 if v <= 3 else 63
        mem += bytes(2 * ndef)
        esize = 9 if v <= 3 else 14
        entries = len(mem)
        mem += bytes(esize * len(self.objects))
        children = {}
        for i, (name, short, parent, attrs, props) in enumerate(self.objects, 1):
            if parent:
                children.setdefault(self.o(parent), []).append(i)
        for i, (name, short, parent, attrs, props) in enumerate(self.objects, 1):
            e = entries + esize * (i - 1)
            for a in attrs:
                mem[e + a // 8] |= 0x80 >> (a % 8)
            par = self.o(parent) if parent else 0
            sibs = children.get(par, []) if par else []
            sib = sibs[sibs.index(i) + 1] if par and sibs.index(i) + 1 < len(sibs) else 0
            kids = children.get(i, [])
            child = kids[0] if kids else 0
            ptab = len(mem)
            name_z = zstring(short) if short else b""
            mem.append(len(name_z) // 2)
            mem += name_z
            for num in sorted(props, reverse=True):
                val = props[num]
                data = val if isinstance(val, bytes) else b"\0\0"
                if v <= 3:
                    mem.append(32 * (len(data) - 1) + num)
                elif len(data) <= 2:
                    mem.append((0x40 if len(data) == 2 else 0) | num)
                else:
                    mem += bytes([0x80 | num, 0x80 | (len(data) & 63)])
                if isinstance(val, Ref):
                    pending.append((len(mem), val, 2))
                elif isinstance(val, int):
                    data = bytes([(val >> 8) & 255, val & 255])
                mem += data
            mem.append(0)
            if v <= 3:
                mem[e + 4:e + 9] = bytes([par, sib, child, ptab >> 8, ptab & 255])
            else:
                mem[e + 6:e + 14] = bytes([par >> 8, par & 255, sib >> 8, sib & 255, child >> 8, child & 255,
                                           ptab >> 8, ptab & 255])
        # globals
        align(2)
        sym["globals"] = len(mem)
        for n in range(240):
            val = self.globals.get(n, 0)
            if isinstance(val, Ref):
                pending.append((len(mem), val, 2))
                val = 0
            mem += bytes([(val >> 8) & 255, val & 255])
        for name, data, static in self.arrays:
            if not static:
                align(2)
                sym[name] = len(mem)
                mem += data
        align(2)
        sym["static"] = len(mem)
        for name, data, static in self.arrays:
            if static:
                sym[name] = len(mem)
                mem += data
        # the dictionary
        sym["dict"] = len(mem)
        seps = b".,\""
        mem += bytes([len(seps)]) + seps
        klen = 4 if v <= 3 else 6
        mem.append(klen + 1)
        keys = sorted((dict_key(w, v), w) for w in self.words)
        mem += bytes([len(keys) >> 8, len(keys) & 255])
        for k, w in keys:
            sym["w:" + w] = len(mem)
            mem += k + bytes([self.words[w]])
        # high memory: routines, then strings
        scale = 2 if v <= 3 else 4
        align(scale)
        sym["high"] = len(mem)
        for name in self.order:
            r = self.routines[name]
            r.finish()
            align(scale)
            sym["r:" + name] = len(mem)
            for at, ref in r.fixups:
                pending.append((len(mem) + at, ref, 2))
            mem += r.code
        for name, s in self.strings.items():
            align(scale)
            sym["s:" + name] = len(mem)
            mem += zstring(s)
        align(scale)
        while len(mem) < sym["static"] + 2:
            mem.append(0)
        for pos, ref, width in pending:
            if ref.kind == "routine":
                val = sym["r:" + ref.name] // scale
            elif ref.kind == "string":
                val = sym["s:" + ref.name] // scale
            else:
                base, _, plus = ref.name.partition("+")
                val = sym[base if base in sym else "w:" + base] + int(plus or 0)
            mem[pos], mem[pos + 1] = val >> 8, val & 255
        main = next(n for n in self.order if self.routines[n].main)
        hdr = {0x04: sym["high"], 0x06: sym["r:" + main], 0x08: sym["dict"], 0x0A: sym["objects"],
               0x0C: sym["globals"], 0x0E: sym["static"], 0x18: sym["abbrevs"]}
        mem[0] = v
        mem[2], mem[3] = 0, 1                      # release 1
        for a, val in hdr.items():
            mem[a], mem[a + 1] = val >> 8, val & 255
        mem[0x12:0x18] = self.serial.encode()
        while len(mem) % (2 * scale):
            mem.append(0)
        n = len(mem) // scale
        mem[0x1A], mem[0x1B] = n >> 8, n & 255
        s = sum(mem[0x40:]) & 0xFFFF
        mem[0x1C], mem[0x1D] = s >> 8, s & 255
        self.sym = sym
        return bytes(mem)


# ---- "The Tide Pool" ----

P_NORTH, P_SOUTH, P_DESC = 20, 19, 18         # properties, in descending order
A_SCORED, A_ROOM = 1, 2                        # attributes

INTRO = ("THE TIDE POOL\nA short story for the SurfOS Text Adventure.\n"
         "Type LOOK, NORTH, SOUTH, TAKE, DROP, INVENTORY, SCORE, SAVE, RESTORE or QUIT.\n\n")


def tidepool(version):
    st = Story(version, "261210")
    st.obj("beach", "Beach", attrs=[A_ROOM], props={P_NORTH: 0, P_SOUTH: 0, P_DESC: S("beach")})
    st.obj("pool", "Tide Pool", attrs=[A_ROOM], props={P_SOUTH: 0, P_DESC: S("pool")})
    st.obj("cave", "Sea Cave", attrs=[A_ROOM], props={P_NORTH: 0, P_DESC: S("cave")})
    st.obj("player", "yourself", parent="beach")
    st.obj("shell", "spiral shell", parent="pool")
    st.obj("ledge", "", parent=None)
    # the exits, now that the rooms have numbers
    for name, short, parent, attrs, props in st.objects:
        if name == "beach":
            props[P_NORTH], props[P_SOUTH] = st.o("pool"), st.o("cave")
        elif name == "pool":
            props[P_SOUTH] = st.o("beach")
        elif name == "cave":
            props[P_NORTH] = st.o("beach")
    for name, short, parent, attrs, props in st.objects:
        for k, val in list(props.items()):
            if isinstance(val, int):
                props[k] = bytes([val >> 8, val & 255])
    st.string("beach", "Wet sand runs north to a ring of rocks around a pool, and south to the mouth of a cave in "
                       "the cliff.")
    st.string("pool", "Clear water fills a hollow in the rocks. Anemones close as your shadow falls on them. The "
                      "beach is south.")
    st.string("cave", "The cave smells of salt and old rope. A dry ledge runs along the back wall. Daylight comes "
                      "from the north.")
    st.glob(0, st.o("beach"))                  # the location (the status line's), the score, the moves
    st.word("look", "l", "north", "n", "south", "s", "take", "get", "drop", "inventory", "i", "score", "save",
            "restore", "quit", "q", "shell", "spiral", "undo", "x", "examine")
    text = bytearray(80)
    text[0] = 60
    parse = bytearray(2 + 4 * 10)
    parse[0] = 10
    st.array("text", text)
    st.array("parse", parse)
    pl, sh = st.o("player"), st.o("shell")

    m = st.routine("main", main=True)
    m.text(INTRO)
    m.call("look")
    m.label("loop")
    m.call("turn")
    m.jump("loop")

    t = st.routine("turn", 4)                   # l1 words, l2 the verb, l3 the noun, l4 scratch
    if version >= 5:
        t.call("status")
    t.op("new_line")
    t.text(">")
    if version >= 5:
        t.op("aread", A("text"), A("parse"), store="l4")
    else:
        t.op("read", A("text"), A("parse"))
    t.op("loadb", A("parse"), 1, store="l1")
    t.op("jz", "l1", branch="~words")
    t.op("print_ret", text="I beg your pardon?")
    t.label("words")
    t.op("loadw", A("parse"), 1, store="l2")
    t.op("loadw", A("parse"), 3, store="l3")
    t.op("jz", "l2", branch="~known")
    t.op("print_ret", text="That is not a word I know.")
    t.label("known")
    if version >= 5:
        t.op("je", "l2", A("undo"), branch="do_undo")
        t.op("save_undo", store="l4")
        t.op("je", "l4", 2, branch="~not_undone")
        t.op("print_ret", text="[The last turn is undone.]")
        t.label("not_undone")
    t.op("inc", "&g2")
    t.op("je", "l2", A("look"), A("l"), branch="do_look")
    t.op("je", "l2", A("north"), A("n"), branch="do_north")
    t.op("je", "l2", A("south"), A("s"), branch="do_south")
    t.op("je", "l2", A("take"), A("get"), branch="do_take")
    t.op("je", "l2", A("drop"), branch="do_drop")
    t.op("je", "l2", A("inventory"), A("i"), branch="do_inv")
    t.op("je", "l2", A("score"), branch="do_score")
    t.op("je", "l2", A("save"), branch="do_save")
    t.op("je", "l2", A("restore"), branch="do_restore")
    t.op("je", "l2", A("quit"), A("q"), branch="do_quit")
    t.op("je", "l2", A("examine"), A("x"), branch="do_examine")
    t.op("print_ret", text="That is not something you can do here.")
    t.label("do_look")
    t.call("look")
    t.op("rtrue")
    t.label("do_north")
    t.op("call", R("go"), P_NORTH, store="sp")
    t.op("ret_popped")
    t.label("do_south")
    t.op("call", R("go"), P_SOUTH, store="sp")
    t.op("ret_popped")
    t.label("do_take")
    t.op("je", "l3", A("shell"), A("spiral"), branch="~no_noun")
    t.op("jin", sh, pl, branch="~take_where")
    t.op("print_ret", text="You already have it.")
    t.label("take_where")
    t.op("jin", sh, "g0", branch="~not_here")
    t.op("insert_obj", sh, pl)
    t.op("test_attr", sh, A_SCORED, branch="~take_score")
    t.op("print_ret", text="Taken.")
    t.label("take_score")
    t.op("set_attr", sh, A_SCORED)
    t.op("add", "g1", 10, store="g1")
    t.op("print_ret", text="Taken. It is cool and heavier than it looks.")
    t.label("do_drop")
    t.op("je", "l3", A("shell"), A("spiral"), branch="~no_noun")
    t.op("jin", sh, pl, branch="drop_it")
    t.op("print_ret", text="You don't have it.")
    t.label("drop_it")
    t.op("je", "g0", st.o("cave"), branch="drop_cave")
    t.op("insert_obj", sh, "g0")
    t.op("print_ret", text="Dropped.")
    t.label("drop_cave")
    t.op("insert_obj", sh, st.o("ledge"))
    t.op("add", "g1", 10, store="g1")
    t.text("You set the shell on the dry ledge, where the tide will not reach it. That seems right.\n\n")
    t.text("*** The end ***\n")
    t.op("quit")
    t.label("do_inv")
    t.op("get_child", pl, store="l4", branch="inv_some")
    t.op("print_ret", text="You are empty-handed.")
    t.label("inv_some")
    t.text("You carry: ")
    t.op("print_obj", "l4")
    t.op("print_ret", text=".")
    t.label("do_score")
    t.text("Your score is ")
    t.op("print_num", "g1")
    t.text(" of 20, in ")
    t.op("print_num", "g2")
    t.op("print_ret", text=" moves.")
    t.label("do_examine")
    t.op("je", "l3", A("shell"), A("spiral"), branch="~no_noun")
    t.op("print_ret", text="Pale ridges wind around it to a point. Something small lived in it once.")
    t.label("no_noun")
    t.op("print_ret", text="You see nothing like that.")
    t.label("not_here")
    t.op("print_ret", text="It isn't here.")
    t.label("do_save")
    if version >= 5:
        t.op("save", store="l4")
        t.op("je", "l4", 2, branch="restored")
        t.op("jz", "l4", branch="failed")
        t.op("print_ret", text="Saved.")
    else:
        t.op("save3", branch="saved")
        t.label("failed")
        t.op("print_ret", text="Failed.")
        t.label("saved")
        t.op("print_ret", text="Saved.")
    t.label("do_restore")
    if version >= 5:
        t.op("restore", store="l4")
        t.label("failed")
        t.op("print_ret", text="Failed.")
        t.label("restored")
        t.text("Restored.\n")
        t.call("look")
        t.op("rtrue")
    else:
        t.op("restore3", branch="rtrue")
        t.op("print_ret", text="Failed.")
    if version >= 5:
        t.label("do_undo")
        t.op("restore_undo", store="l4")
        t.op("print_ret", text="There is nothing to undo.")
    t.label("do_quit")
    t.op("print", text="Goodbye.\n")
    t.op("quit")

    g = st.routine("go", 2)                     # l1 the direction's property
    g.op("get_prop", "g0", "l1", store="l2")
    g.op("jz", "l2", branch="~go_on")
    g.op("print_ret", text="You can't go that way.")
    g.label("go_on")
    g.op("store", "&g0", "l2")
    g.op("insert_obj", pl, "l2")
    g.call("look")
    g.op("rtrue")

    lk = st.routine("look", 2)
    if version >= 5:
        lk.op("set_text_style", 2)
    lk.op("print_obj", "g0")
    if version >= 5:
        lk.op("set_text_style", 0)
    lk.op("new_line")
    lk.op("get_prop", "g0", P_DESC, store="l1")
    lk.op("print_paddr", "l1")
    lk.op("new_line")
    lk.op("get_child", "g0", store="l1", branch="~rtrue")
    lk.label("each")
    lk.op("je", "l1", pl, branch="next")
    lk.text("There is a ")
    lk.op("print_obj", "l1")
    lk.text(" here.\n")
    lk.label("next")
    lk.op("get_sibling", "l1", store="l1", branch="each")
    lk.op("rtrue")

    if version >= 5:
        s = st.routine("status", 1)             # the story's own status line in the upper window (8.7)
        s.op("split_window", 1)
        s.op("set_window", 1)
        s.op("set_text_style", 1)
        s.op("set_cursor", 1, 1)
        s.op("erase_line", 1)
        s.text(" ")
        s.op("print_obj", "g0")
        s.op("loadb", 0, 0x21, store="l1")
        s.op("sub", "l1", 14, store="l1")
        s.op("set_cursor", 1, "l1")
        s.text("Score: ")
        s.op("print_num", "g1")
        s.op("set_text_style", 0)
        s.op("set_window", 0)
        s.op("rtrue")
    return st.build()


# ---- zops: the instructions' test ----

def zops():
    st = Story(5, "261210")
    st.obj("box", "box", attrs=[3, 47], props={10: b"\x01", 7: b"\x12\x34", 5: b"abcdef"})
    st.obj("ball", "ball", parent="box")
    st.obj("cube", "cube", parent="box")
    st.obj("pin", "pin")
    st.word("take", "shell")
    st.array("buf", bytes(64))
    st.array("tab", bytes([0, 10, 0, 20, 0, 30, 0, 40]))
    text = bytearray(40)
    text[0] = 30
    st.array("text", text)
    parse = bytearray(2 + 4 * 4)
    parse[0] = 4
    st.array("parse", parse)
    st.array("ztext", b"take shell")
    st.array("rows", b"abcd")
    st.array("out", bytes(8))

    m = st.routine("main", main=True)
    m.call("t")
    m.op("quit")

    t = st.routine("t", 4)

    def num(label, *ins):
        t.text(label + "=")
        for i in ins:
            i()
        t.op("print_num", "sp")
        t.op("new_line")

    num("add", lambda: t.op("add", 30000, 30000, store="sp"))
    num("sub", lambda: t.op("sub", 5, 9, store="sp"))
    num("mul", lambda: t.op("mul", -3, 7, store="sp"))
    num("div", lambda: t.op("div", -7, 2, store="sp"))
    num("mod", lambda: t.op("mod", -7, 2, store="sp"))
    num("div2", lambda: t.op("div", 7, -2, store="sp"))
    num("mod2", lambda: t.op("mod", 7, -2, store="sp"))
    num("or", lambda: t.op("or", 0x0F, 0xF0, store="sp"))
    num("and", lambda: t.op("and", 0xFF, 0x0F, store="sp"))
    num("not", lambda: t.op("not", 0, store="sp"))
    num("lsh", lambda: t.op("log_shift", 1, 3, store="sp"))
    num("rsh", lambda: t.op("log_shift", 0x8000, -1, store="sp"))
    num("ash", lambda: t.op("art_shift", -16, -2, store="sp"))
    # the stack's top read and replaced in place
    t.op("push", 5)
    t.op("inc_chk", "&sp", 5, branch="~f1")
    t.op("store", "&sp", 7)
    t.op("load", "&sp", store="l1")
    t.op("pull", "&l2")
    t.text("stk=")
    t.op("print_num", "l1")
    t.op("print_num", "l2")
    t.op("new_line")
    t.label("f1")
    # signed comparisons, je of four, test
    t.op("jl", -1, 1, branch="~f2")
    t.op("jg", 1, -1, branch="~f2")
    t.op("je", 9, 1, 2, 9, branch="~f2")
    t.op("test", 0xF3, 0x33, branch="~f2")
    t.text("cmp=ok\n")
    t.label("f2")
    # stream 3
    t.op("output_stream", 3, A("buf"))
    t.text("hello")
    t.op("output_stream", -3)
    t.text("s3=")
    t.op("loadw", A("buf"), 0, store="sp")
    t.op("print_num", "sp")
    t.op("loadb", A("buf"), 2, store="sp")
    t.op("print_char", "sp")
    t.op("new_line")
    # scan_table, copy_table
    num("scan", lambda: t.op("scan_table", 30, A("tab"), 4, store="sp", branch="~fs"))
    t.label("fs")
    t.op("copy_table", A("tab"), A("out"), 8)
    num("copy", lambda: t.op("loadw", A("out"), 3, store="sp"))
    # catch and throw, check_arg_count, call_vn
    num("throw", lambda: t.op("call", R("catcher"), store="sp"))
    t.op("call_vn", R("args"), 1, 2)
    # the predictable generator
    t.op("random", -3, store="l1")
    t.text("rnd=")
    for _ in range(4):
        t.op("random", 10, store="sp")
        t.op("print_num", "sp")
    t.op("new_line")
    # objects and properties
    num("prop", lambda: t.op("get_prop", st.o("box"), 7, store="sp"))
    num("prop1", lambda: t.op("get_prop", st.o("box"), 10, store="sp"))
    num("pdef", lambda: t.op("get_prop", st.o("box"), 3, store="sp"))
    num("plen", lambda: (t.op("get_prop_addr", st.o("box"), 5, store="sp"), t.op("get_prop_len", "sp", store="sp")))
    num("pnext", lambda: t.op("get_next_prop", st.o("box"), 7, store="sp"))
    t.op("put_prop", st.o("box"), 7, 999)
    num("put", lambda: t.op("get_prop", st.o("box"), 7, store="sp"))
    t.op("test_attr", st.o("box"), 47, branch="~fa")
    t.op("clear_attr", st.o("box"), 3)
    t.op("test_attr", st.o("box"), 3, branch="fa")
    t.text("attr=ok\n")
    t.label("fa")
    t.op("insert_obj", st.o("pin"), st.o("box"))
    t.text("tree=")
    t.op("get_child", st.o("box"), store="l1", branch="~ft")
    t.label("tl")
    t.op("print_obj", "l1")
    t.text(" ")
    t.op("get_sibling", "l1", store="l1", branch="tl")
    t.op("remove_obj", st.o("ball"))
    t.op("get_parent", st.o("ball"), store="sp")
    t.op("print_num", "sp")
    t.label("ft")
    t.op("new_line")
    # tokenise and encode_text
    t.op("storeb", A("text"), 1, 10)
    t.op("copy_table", A("ztext"), Ref("addr", "text+2"), 10)
    t.op("tokenise", A("text"), A("parse"))
    t.text("tok=")
    t.op("loadb", A("parse"), 1, store="sp")
    t.op("print_num", "sp")
    t.op("loadb", A("parse"), 9, store="sp")
    t.op("print_num", "sp")
    t.op("loadw", A("parse"), 3, store="sp")
    t.op("je", "sp", A("shell"), branch="~fk")
    t.text("+")
    t.label("fk")
    t.op("new_line")
    t.op("encode_text", A("ztext"), 4, 0, A("out"))
    t.op("loadw", A("out"), 0, store="l1")
    t.op("loadw", A("take"), 0, store="l2")
    t.op("je", "l1", "l2", branch="~fe")
    t.text("enc=ok\n")
    t.label("fe")
    # print_table, unicode, verify, piracy
    t.op("print_table", A("rows"), 2, 2)
    t.op("new_line")
    t.op("print_unicode", 0xE9)
    t.op("check_unicode", 0xE9, store="sp")
    t.op("print_num", "sp")
    t.op("new_line")
    t.op("verify", branch="~fv")
    t.op("piracy", branch="~fv")
    t.text("verify=ok\n")
    t.label("fv")
    # the upper window
    t.op("split_window", 2)
    t.op("set_window", 1)
    t.op("set_cursor", 2, 3)
    t.text("UP")
    t.op("get_cursor", A("out"))
    t.op("set_window", 0)
    t.text("cur=")
    t.op("loadw", A("out"), 0, store="sp")
    t.op("print_num", "sp")
    t.op("loadw", A("out"), 1, store="sp")
    t.op("print_num", "sp")
    t.op("new_line")
    # undo
    t.op("store", "&g5", 1)
    t.op("save_undo", store="l1")
    t.op("je", "l1", 2, branch="undone")
    t.op("store", "&g5", 2)
    t.op("restore_undo", store="l1")
    t.text("undo=failed\n")
    t.op("rtrue")
    t.label("undone")
    t.text("undo=")
    t.op("print_num", "g5")
    t.op("new_line")
    t.text("done\n")
    t.op("rtrue")

    c = st.routine("catcher", 1)
    c.op("catch", store="l1")
    c.op("call_vn", R("thrower"), "l1")
    c.text("not reached\n")
    c.op("rfalse")
    th = st.routine("thrower", 1)
    th.op("throw", 99, "l1")
    a = st.routine("args", 3)
    a.text("args=")
    a.op("check_arg_count", 2, branch="~fa1")
    a.text("2y")
    a.label("fa1")
    a.op("check_arg_count", 3, branch="fa2")
    a.text("3n")
    a.label("fa2")
    a.op("new_line")
    a.op("rtrue")
    data = st.build()
    return data


def stories():
    return {"tidepool.z3": tidepool(3), "tidepool.z5": tidepool(5), "zops.z5": zops()}


def main(argv):
    if len(argv) >= 2 and argv[1] == "--check":
        made, status = stories(), 0
        for path in argv[2:]:
            with open(path, "rb") as f:
                if f.read() != made.get(os.path.basename(path)):
                    print("zstory.py: %s is not what tools/zstory.py makes" % path, file=sys.stderr)
                    status = 1
        return status
    if len(argv) != 2:
        print(__doc__.split("\n\n")[-1], file=sys.stderr)
        return 2
    os.makedirs(argv[1], exist_ok=True)
    for name, data in stories().items():
        with open(os.path.join(argv[1], name), "wb") as f:
            f.write(data)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
