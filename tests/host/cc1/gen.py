#!/usr/bin/env python3
"""Programs for cc1's differential tests (tests/host/cc1/oracle.sh), written out by a seed.

    gen.py init SEED COUNT      objects of random types with random initialisers: braces left out,
                                designators (nested, repeated, out of order), strings, arrays whose
                                size the initialiser gives; each as a static object, as an automatic
                                one, and as an automatic one whose values are not constants
    gen.py layout SEED COUNT    structures with random bit-fields and members, packed and aligned by
                                attributes on the structure, on single members, among a pointer's
                                qualifiers and on typedefs, their names now and then in doubled parentheses:
                                sizes, offsets, alignments, where each field's bits are, what reads and updates give
    gen.py big SEED COUNT       one function of COUNT statements over 600 locals
    gen.py cmp SEED COUNT       integers compared with floating expressions of every shape (a constant, an
                                object, arithmetic, casts, signs, ?:, commas, calls, assignments), at run
                                time and folded: whether the integer is rounded first depends on the shape
    gen.py kr SEED COUNT        functions with a prototype and an old-style definition, in either order,
                                called before the definition, after it and through a pointer
    gen.py scope SEED COUNT     functions and arrays declared again inside blocks, nested, with a prototype
                                or a size and without, before and after the definition: calls and sizeof

Each program prints; the oracle builds it with GCC and with cc1 and compares what the two print.
Nothing here knows what the right output is: only what is valid C that means one thing. The same
seed gives the same program on every host (Python's random, seeded with an integer).
"""
import random
import sys

rng = random.Random()
out = []


def emit(s):
    out.append(s)


# --- init --------------------------------------------------------------------------------------

class Scalar:
    def __init__(self, name, kind, bits=0):
        self.name, self.kind, self.bits = name, kind, bits

    def decl(self, what):
        return '%s %s%s' % (self.name, what, ':%d' % self.bits if self.bits else '')

    def value(self):
        if self.bits:
            lo, hi = (0, (1 << self.bits) - 1) if 'unsigned' in self.name else (-(1 << (self.bits - 1)), (1 << (self.bits - 1)) - 1)
            return ('i', rng.randint(lo, hi))
        if self.kind == 'c':
            return ('i', rng.randint(1, 120))
        if self.kind == 's':
            return ('i', rng.randint(-30000, 30000))
        if self.kind == 'i':
            return ('i', rng.randint(-10 ** 9, 10 ** 9))
        if self.kind == 'l':
            return ('l', rng.randint(-10 ** 15, 10 ** 15))
        return ('d', rng.randint(-4000, 4000))


class Arr:
    def __init__(self, elem, n):
        self.elem, self.n = elem, n             # n None: the initialiser gives the size

    def decl(self, what):
        return self.elem.decl('%s[%s]' % (what, '' if self.n is None else self.n))


class Agg:
    def __init__(self, name, union, members):
        self.name, self.union, self.members = name, union, members      # members: (name, type)

    def decl(self, what):
        return '%s %s' % (self.name, what)


CHAR = Scalar('char', 'c')
SCALARS = [CHAR, Scalar('short', 's'), Scalar('int', 'i'), Scalar('int', 'i'), Scalar('long long', 'l'),
           Scalar('double', 'd'), Scalar('unsigned char', 'c')]


def is_agg(t):
    return isinstance(t, (Arr, Agg))


def elements(t, limit=5):
    """(designator, type) of each element; a union's are all its members"""
    if isinstance(t, Arr):
        return [('[%d]' % i, t.elem) for i in range(t.n if t.n is not None else limit)]
    return [('.' + n, mt) for n, mt in t.members]


def leaves(t):
    """how many values fill t when they are written without braces: a union takes its first member's"""
    if isinstance(t, Scalar):
        return 1
    if isinstance(t, Arr):
        return (t.n if t.n is not None else 1000) * leaves(t.elem)
    if t.union:
        return leaves(t.members[0][1])
    return sum(leaves(mt) for _, mt in t.members)


def flat(t, count):
    """count values, without braces, that fill t from its start"""
    vals = []

    def walk(u):
        if len(vals) >= count:
            return
        if isinstance(u, Scalar):
            vals.append(u.value())
        elif isinstance(u, Arr):
            for _ in range(u.n if u.n is not None else 1000):
                if len(vals) >= count:
                    return
                walk(u.elem)
        elif u.union:
            walk(u.members[0][1])
        else:
            for _, mt in u.members:
                walk(mt)
    walk(t)
    return vals


def is_text(t):
    return isinstance(t, Arr) and isinstance(t.elem, Scalar) and t.elem.kind == 'c'


def text_for(t):
    n = rng.randint(0, t.n - 1 if t.n is not None else 4)
    return ('s', ''.join(rng.choice('abcxyz019 ') for _ in range(n)))


def item_for(t, may_elide, last):
    """the items (a list: more than one when braces are left out) that initialise one element of type t"""
    if isinstance(t, Scalar):
        return [t.value()]
    if is_text(t) and rng.random() < 0.5:
        s = text_for(t)
        return [s] if rng.random() < 0.7 else [('b', [s])]
    if may_elide and rng.random() < 0.3:
        # without braces: all of it, or only its start when nothing follows that could be taken for the rest
        total = leaves(t)
        return flat(t, rng.randint(1, total) if last else total)
    return [('b', braced(t))]


def braced(t):
    """the items between the braces of an initialiser for the aggregate or array t"""
    el = elements(t)
    items = []
    if rng.random() < 0.4:
        # designated: any order, some twice (the later one counts), some followed by what comes after them
        for _ in range(rng.randint(1, 4)):
            i = rng.randrange(len(el))
            des, et = el[i]
            through_union = isinstance(t, Agg) and t.union
            before = sum(leaves(x) for _, x in el[:i])          # values that fill t up to this element
            chain = 0
            while is_agg(et) and not is_text(et) and rng.random() < 0.45:
                sub = elements(et, 3)
                j = rng.randrange(len(sub))
                through_union = through_union or (isinstance(et, Agg) and et.union)
                before += sum(leaves(x) for _, x in sub[:j])
                des += sub[j][0]
                et = sub[j][1]
                chain += 1
            items.append(('=', des, item_for(et, False, False)[0]))
            if through_union or rng.random() < 0.6:
                continue
            if chain == 0:
                # [i] = v, w: w is for the element after
                for k in range(1, rng.randint(0, min(2, len(el) - 1 - i)) + 1):
                    items.extend(item_for(el[i + k][1], False, False))
            elif isinstance(et, Scalar):
                # .m.n = v, w: w goes on from inside m, and out of it when m is full
                more = min(rng.randint(0, 3), leaves(t) - before - 1)
                if more > 0:
                    items.extend(flat(t, before + 1 + more)[before + 1:])
        return items
    k = 1 if isinstance(t, Agg) and t.union else rng.randint(1, len(el))        # a union is its first member
    for i in range(k):
        items.extend(item_for(el[i][1], True, i == k - 1))
    return items


def render(item, dynamic):
    kind = item[0]
    if kind == 'b':
        return '{ ' + ', '.join(render(x, dynamic) for x in item[1]) + ' }'
    if kind == '=':
        return '%s = %s' % (item[1], render(item[2], dynamic))
    if kind == 's':
        return '"%s"' % item[1]
    if kind == 'i':
        return 'idi(%d)' % item[1] if dynamic else '%d' % item[1]
    if kind == 'l':
        return 'idl(%dLL)' % item[1] if dynamic else '%dLL' % item[1]
    return 'idd(%d * 0.25)' % item[1] if dynamic else '%d * 0.25' % item[1]


def printer(t, expr, depth=0):
    """statements that print every value in the object expr of type t"""
    if isinstance(t, Scalar):
        if t.kind == 'l':
            return ['printf("%%lld ", (long long)%s);' % expr]
        if t.kind == 'd':
            return ['printf("%%g ", (double)%s);' % expr]
        return ['printf("%%d ", (int)%s);' % expr]
    if isinstance(t, Arr):
        v = 'k%d' % depth
        n = t.n if t.n is not None else '(int)(sizeof(%s) / sizeof(%s[0]))' % (expr, expr)
        body = printer(t.elem, '%s[%s]' % (expr, v), depth + 1)
        return ['{ int %s; for(%s = 0; %s < %s; %s++) { %s } }' % (v, v, v, n, v, ' '.join(body))]
    res = []
    for n, mt in t.members:
        if t.union and isinstance(mt, Scalar) and mt.kind == 'd':
            continue                             # a double's bytes left by another member need not be a number
        res.extend(printer(mt, '%s.%s' % (expr, n), depth))
    return res


def init_prog(count):
    types = []
    emit('/* written by tests/host/cc1/gen.py init: initialisers of every shape, for cc1 against GCC */')
    emit('int printf(const char *fmt, ...);')
    emit('static int idi(int v) { return v; }')
    emit('static long long idl(long long v) { return v; }')
    emit('static double idd(double v) { return v; }')

    def pick(depth):
        r = rng.random()
        if depth < 3 and types and r < 0.35:
            return rng.choice(types)
        if depth < 3 and r < 0.6:
            e = pick(depth + 1)
            return Arr(e, rng.randint(1, 3 if is_agg(e) else 5))
        return rng.choice(SCALARS)

    calls = []
    for k in range(count):
        # a new struct or union of two to four members, some of the kinds made before
        union = rng.random() < 0.25
        members = []
        for m in range(rng.randint(2, 4)):
            mt = pick(1)
            if not union and isinstance(mt, Scalar) and mt.kind == 'i' and rng.random() < 0.2:
                mt = Scalar(rng.choice(['int', 'unsigned']), 'i', rng.randint(1, 31))
            members.append(('m%d' % m, mt))
        t = Agg('%s T%d' % ('union' if union else 'struct', k), union, members)
        emit('%s { %s; };' % (t.name, '; '.join(mt.decl(n) for n, mt in members)))
        types.append(t)
        # an object of it, or an array of it, or an array of arrays, with or without its size
        r = rng.random()
        obj = t if r < 0.4 else Arr(t, rng.choice([None, 2, 3])) if r < 0.8 else Arr(Arr(rng.choice(SCALARS[:4]), rng.randint(2, 3)), rng.choice([None, 2]))
        if is_text(obj):
            obj = t
        items = ('b', braced(obj))
        name = 'g%d' % k
        emit('static %s = %s;' % (obj.decl(name), render(items, False)))
        body = ['printf("%d: %%d: ", (int)sizeof(%s));' % (k, name)] + printer(obj, name)
        body.append('{ %s = %s; printf("| %%d: ", (int)sizeof(a));' % (obj.decl('a'), render(items, False)))
        body.extend(printer(obj, 'a'))
        body.append('}')
        body.append('{ %s = %s; printf("| ");' % (obj.decl('d'), render(items, True)))
        body.extend(printer(obj, 'd'))
        body.append('}')
        body.append('printf("\\n");')
        emit('static void t%d(void) { %s }' % (k, '\n    '.join(body)))
        calls.append('t%d();' % k)
    emit('int main(void) { %s return 0; }' % ' '.join(calls))


# --- layout ------------------------------------------------------------------------------------

FIELD_TYPES = [('char', 8, True), ('signed char', 8, True), ('unsigned char', 8, False), ('short', 16, True),
               ('unsigned short', 16, False), ('int', 32, True), ('unsigned', 32, False), ('long', 32, True),
               ('unsigned long', 32, False), ('_Bool', 1, False),
               # typedefs that give a type the alignment it has anyway: a bit-field of one is laid out as any other
               # (one that raises the alignment is refused by cc1: GCC lays such a field out by rules of its own)
               ('ni4', 32, True), ('ns2', 16, True), ('nc1', 8, True)]
NATURAL_TYPES = [('ni4', 'int', 4), ('ns2', 'short', 2), ('nc1', 'signed char', 1)]
PLAIN_TYPES = ['char', 'short', 'int', 'long long', 'unsigned char', 'double']
# typedefs that raise an alignment: a member of one moves, and takes its structure's alignment with it
ALIGNED_TYPES = [('ac2', 'char', 2), ('as4', 'short', 4), ('ai8', 'int', 8), ('al16', 'long long', 16), ('ai4', 'int', 4)]


# what may stand among a pointer's qualifiers
POINTER_ATTRS = ['', '', ' const', ' __attribute__((packed))', ' const __attribute__((packed))', ' __attribute__((aligned(8)))',
                 ' __attribute__((packed, aligned(8)))', ' __attribute__((aligned(4))) volatile', ' __attribute__((packed)) const',
                 ' __attribute__((aligned(16)))']


def parens(name):
    """the name, now and then in parentheses, and those in parentheses again: it declares the same"""
    r = rng.random()
    return name if r < 0.8 else '(%s)' % name if r < 0.87 else '((%s))' % name if r < 0.95 else '(((%s)))' % name


def layout_prog(count):
    emit('/* written by tests/host/cc1/gen.py layout: bit-fields, packed and aligned members and types, for cc1 against GCC */')
    emit('int printf(const char *fmt, ...);')
    emit('void *memset(void *p, int c, unsigned n);')
    emit('static void dump(const void *p, unsigned n) { const unsigned char *b = p; unsigned i; '
         'for(i = 0; i < n; i++) printf("%02x", b[i]); printf(" "); }')
    emit('static void fill(void *p, unsigned n) { unsigned char *b = p; unsigned i; for(i = 0; i < n; i++) b[i] = (unsigned char)(i * 37 + 11); }')
    for name, base, n in ALIGNED_TYPES + NATURAL_TYPES:
        emit('typedef %s %s __attribute__((aligned(%d)));' % (base, name, n))
    calls = []
    made = []                                    # the structures so far, as member types of later ones
    for k in range(count):
        packed = rng.random() < 0.45
        union = rng.random() < 0.1
        decls, fields, plains, scalars, inits = [], [], [], [], []
        for m in range(rng.randint(2, 7)):
            r = rng.random()
            if r < 0.55:
                tn, bits, signed = rng.choice(FIELD_TYPES)
                w = rng.randint(1, bits) if rng.random() < 0.6 else rng.randint(1, min(bits, 9))
                if r < 0.05:
                    decls.append('%s : %d' % (tn, rng.choice([0, w]) if bits > 1 else 0))        # padding, or "to the next boundary"
                    continue
                decls.append('%s %s : %d%s' % (tn, parens('f%d' % m), w, ' __attribute__((packed))' if rng.random() < 0.25 else ''))
                fields.append(('f%d' % m, w, signed and tn != '_Bool'))
                lo, hi = (-(1 << (w - 1)), (1 << (w - 1)) - 1) if signed and tn != '_Bool' else (0, (1 << w) - 1)
                inits.append('%d' % rng.randint(lo, hi))
                continue
            # an ordinary member: a scalar, a small array, a type with a raised alignment, an earlier structure
            a = rng.random()
            attr = ['packed'] if a < 0.2 else ['aligned(%d)' % rng.choice([1, 2, 4, 8, 16])] if a < 0.4 else \
                ['packed', 'aligned(%d)' % rng.choice([1, 2, 4, 8])] if a < 0.5 else []
            attr = ' __attribute__((%s))' % ', '.join(attr) if attr else ''
            front = attr and rng.random() < 0.3      # before the type or after the name: the same to GCC
            pre, post = (attr.strip() + ' ', '') if front else ('', attr)
            t = rng.random()
            if t < 0.15 and made:
                decls.append('%s%s %s%s' % (pre, rng.choice(made), parens('p%d' % m), post))
                inits.append('{ 0 }')
            elif t < 0.3:
                decls.append('%s%s %s%s' % (pre, rng.choice(ALIGNED_TYPES)[0], parens('p%d' % m), post))
                scalars.append('p%d' % m)
                inits.append('%d' % rng.randint(-100, 100))
            elif t < 0.4:
                decls.append('%schar %s[3]%s' % (pre, parens('p%d' % m), post))
                inits.append('{ 1, 2, 3 }')
            elif t < 0.55:
                # a pointer, with attributes among its qualifiers: packed is ignored there, aligned is the member's
                stars = ' *%s' % rng.choice(POINTER_ATTRS)
                if rng.random() < 0.2:           # on a pointer that is pointed to they change nothing here
                    stars = ' *%s' % rng.choice(POINTER_ATTRS) + stars
                decls.append('%s%s%s %s%s' % (pre, rng.choice(PLAIN_TYPES), stars, parens('p%d' % m), post))
                inits.append('0')
            else:
                decls.append('%s%s %s%s' % (pre, rng.choice(PLAIN_TYPES), parens('p%d' % m), post))
                scalars.append('p%d' % m)
                inits.append('%d' % rng.randint(-100, 100))
            plains.append('p%d' % m)
        if not fields and not plains:
            decls.append('int p9')
            plains.append('p9')
            scalars.append('p9')
            inits.append('1')
        kind = 'union' if union else 'struct'
        sattr = (['packed'] if packed else []) + (['aligned(%d)' % rng.choice([2, 4, 8, 16])] if rng.random() < 0.25 else [])
        emit('%s L%d { %s; }%s;' % (kind, k, '; '.join(decls), ' __attribute__((%s))' % ', '.join(sattr) if sattr else ''))
        made.append('%s L%d' % (kind, k))
        if rng.random() < 0.2:
            emit('typedef %s L%d L%da __attribute__((aligned(16)));' % (kind, k, k))
            made.append('L%da' % k)
        first = inits[0]
        emit('static %s L%d g%d = { %s };' % (kind, k, k, first if union else ', '.join(inits)))
        body = ['%s L%d v;' % (kind, k), 'printf("%d: %%d %%d: ", (int)sizeof(v), (int)__builtin_offsetof(struct { char c; %s L%d x; }, x));'
                % (k, kind, k), 'dump(&g%d, sizeof(v));' % k]
        for p in plains:
            body.append('printf("%%d ", (int)__builtin_offsetof(%s L%d, %s));' % (kind, k, p))
        for p in scalars:
            body.append('memset(&v, 0, sizeof(v)); v.%s = -1; dump(&v, sizeof(v));' % p)
        for f, w, signed in fields:
            body.append('memset(&v, 0, sizeof(v)); v.%s = -1; dump(&v, sizeof(v));' % f)
            body.append('memset(&v, 255, sizeof(v)); v.%s = 0; dump(&v, sizeof(v));' % f)
            body.append('fill(&v, sizeof(v)); printf("%%d ", (int)v.%s);' % f)
            body.append('v.%s += 3; printf("%%d ", (int)v.%s); v.%s++; printf("%%d ", (int)v.%s--); printf("%%d ", (int)(v.%s = 5)); dump(&v, sizeof(v));'
                        % (f, f, f, f, f))
            body.append('printf("%%d ", v.%s - 40 < 0);' % f)
        body.append('{ %s L%d a = { %s }; %s %s }'
                    % (kind, k, first if union else ', '.join(inits),
                       ' '.join('printf("%%d ", (int)a.%s);' % f for f, _, _ in ([] if union else fields)),
                       ' '.join('printf("%%d ", (int)a.%s);' % p for p in ([] if union else scalars))))
        body.append('printf("\\n");')
        emit('static void t%d(void) { %s }' % (k, '\n    '.join(body)))
        calls.append('t%d();' % k)
    emit('int main(void) { %s return 0; }' % ' '.join(calls))


# --- big ---------------------------------------------------------------------------------------

def big_prog(count):
    nu, nl, nd = 300, 200, 100
    emit('/* written by tests/host/cc1/gen.py big: one very large function, for cc1 against GCC */')
    emit('int printf(const char *fmt, ...);')
    emit('static unsigned seed(unsigned i) { return i * 2654435761u + 12345u; }')
    emit('int main(void) {')
    emit('    unsigned %s;' % ', '.join('u%d = seed(%d)' % (i, i) for i in range(nu)))
    emit('    unsigned long long %s;' % ', '.join('l%d = seed(%d) * 0x100000001ULL' % (i, i + 1000) for i in range(nl)))
    emit('    double %s;' % ', '.join('d%d = %d * 0.125' % (i, i + 1) for i in range(nd)))
    emit('    unsigned sum = 0, n; unsigned long long lsum = 0; double dsum = 0;')

    def u():
        return 'u%d' % rng.randrange(nu)

    def l():
        return 'l%d' % rng.randrange(nl)

    def d():
        return 'd%d' % rng.randrange(nd)

    for _ in range(count):
        r = rng.randrange(14)
        if r == 0:
            emit('    %s = %s %s %s;' % (u(), u(), rng.choice('+-*^|&'), u()))
        elif r == 1:
            emit('    %s = %s %s (%s & 31);' % (u(), u(), rng.choice(['<<', '>>']), u()))
        elif r == 2:
            emit('    %s = %s %s (%s | 1);' % (u(), u(), rng.choice('/%'), u()))
        elif r == 3:
            emit('    %s = %s %s %s;' % (l(), l(), rng.choice('+-*^|&'), l()))
        elif r == 4:
            emit('    %s = %s %s (%s & 63);' % (l(), l(), rng.choice(['<<', '>>']), u()))
        elif r == 5:
            emit('    %s = %s %s (%s | 1);' % (l(), l(), rng.choice('/%'), l()))
        elif r == 6:
            emit('    %s = (%s + %s) * 0.5;' % (d(), d(), d()))
        elif r == 7:
            emit('    if(%s %s %s) %s += %d; else %s ^= %s;' % (u(), rng.choice(['<', '>', '==', '!=', '<=']), u(), u(), rng.randint(1, 99), l(), u()))
        elif r == 8:
            emit('    %s = (unsigned)%s + (int)(short)%s;' % (u(), l(), u()))
        elif r == 9:
            emit('    %s += %s; %s -= (long long)(int)%s;' % (l(), u(), l(), u()))
        elif r == 10:
            emit('    %s = (double)(%s & 1023) * 0.125 - %s * 0.5;' % (d(), u(), d()))
        elif r == 11:
            emit('    %s = %s < %s ? %s : (unsigned)(%s >> 7);' % (u(), d(), d(), u(), l()))
        elif r == 12:
            emit('    for(n = %s & 7; n; n--) %s = %s * 3 + %d;' % (u(), u(), u(), rng.randint(0, 255)))
        else:
            emit('    %s = (unsigned)(int)%s + (%s > %s);' % (u(), d(), l(), l()))
    emit('    %s' % ' '.join('sum = sum * 31 + u%d;' % i for i in range(nu)))
    emit('    %s' % ' '.join('lsum = lsum * 31 + l%d;' % i for i in range(nl)))
    emit('    %s' % ' '.join('dsum += d%d;' % i for i in range(nd)))
    emit('    printf("%u %llu %.17g\\n", sum, lsum, dsum);')
    emit('    return 0;')
    emit('}')


# --- cmp ---------------------------------------------------------------------------------------

# values a float holds exactly, and integers beside them that a float or a double does not hold
FP_VALUES = ['16777216', '16777218', '16777220', '9007199254740992', '9007199254740996', '2147483648', '4294967296',
             '9223372036854775808', '1', '3']
INT_VALUES = [('16777217', 'int', ''), ('16777219', 'int', ''), ('2147483647', 'int', ''), ('4294967295', 'unsigned', 'u'),
              ('16777217', 'long long', 'LL'), ('9007199254740993', 'long long', 'LL'), ('9007199254740995', 'long long', 'LL'),
              ('9223372036854775807', 'long long', 'LL'), ('18446744073709551615', 'unsigned long long', 'ULL'),
              ('9223372036854775809', 'unsigned long long', 'ULL'), ('3', 'int', ''), ('1', 'unsigned', 'u')]
FP_TYPES = [('float', 'f', 'f'), ('double', 'd', ''), ('long double', 'l', 'L')]


def cmp_prog(count):
    """An integer compared with a floating expression of every shape: whether the integer is rounded to the
    floating operand's type first depends on that operand's form (see run/fpcmp.c), and on nothing else."""
    temps = []

    def literal(t):
        return '%s.0%s' % (rng.choice(FP_VALUES), FP_TYPES[t][2])

    def narrower(t):
        return rng.randrange(t + 1)

    def gen(depth, const, t):
        """a floating expression of type FP_TYPES[t], of constants only when const"""
        r = rng.random()
        if depth <= 0 or r < 0.2:
            if const or rng.random() < 0.3:
                return literal(t)
            return '%s%d' % (FP_TYPES[t][1], rng.randrange(len(FP_VALUES)))
        if r < 0.32:
            return '(%s)%s' % (FP_TYPES[t][0], gen(depth - 1, const, rng.randrange(3)))
        if r < 0.40:
            return '%s %s' % (rng.choice(['-', '+']), gen(depth - 1, const, t))      # the space: no -- or ++
        if r < 0.62:
            a, b = gen(depth - 1, const, t), gen(depth - 1, const, narrower(t))
            if rng.random() < 0.5:
                a, b = b, a
            return '(%s %s %s)' % (a, rng.choice(['+', '-', '*']), b)
        if r < 0.68:
            v, _, suffix = rng.choice(INT_VALUES)
            return '(%s %s %s%s)' % (gen(depth - 1, const, t), rng.choice(['+', '-']), v, suffix)
        if r < 0.82:
            cond = rng.choice(['1', '0']) if const else rng.choice(['1', '0', 'yes', 'no'])
            return '(%s ? %s : %s)' % (cond, gen(depth - 1, const, t), gen(depth - 1, const, t))
        if const:
            return '(%s)' % gen(depth - 1, const, t)
        if r < 0.88:
            return '(0, %s)' % gen(depth - 1, const, t)
        if r < 0.94:
            return 'id%s(%s)' % (FP_TYPES[t][1], gen(depth - 1, const, rng.randrange(3)))
        temps.append(FP_TYPES[t][0])
        return '(g%d = %s)' % (len(temps) - 1, gen(depth - 1, const, rng.randrange(3)))

    def integer(const):
        k = rng.randrange(len(INT_VALUES))
        v, ty, suffix = INT_VALUES[k]
        if const or rng.random() < 0.3:
            return v + suffix
        if rng.random() < 0.2 and ty in ('int', 'unsigned'):
            return '(%s)i%d' % ('long long' if ty == 'int' else 'unsigned long long', k)
        return 'i%d' % k

    statics, lines = [], []
    for n in range(count):
        const = rng.random() < 0.3
        t = rng.choice([0, 0, 0, 1, 1, 1, 2])
        e, i, op = gen(rng.randint(1, 4), const, t), integer(const), rng.choice(['==', '!=', '<', '<=', '>', '>='])
        text = '%s %s %s' % ((e, op, i) if rng.random() < 0.5 else (i, op, e))
        if const:
            statics.append('static int s%d = %s;' % (n, text))
            lines.append('    r = %s; printf("%%d%%d", s%d, r);' % (text, n))
        else:
            lines.append('    r = %s; printf("%%d", r);' % text)
        if n % 20 == 19:
            lines.append('    printf(" %d\\n");' % (n + 1))
    emit('/* written by tests/host/cc1/gen.py cmp: integers compared with floating expressions, for cc1 against GCC */')
    emit('int printf(const char *fmt, ...);')
    emit('static float idf(float x) { return x; }')
    emit('static double idd(double x) { return x; }')
    emit('static long double idl(long double x) { return x; }')
    emit('static volatile int yes = 1, no = 0;')
    for tn, letter, suffix in FP_TYPES:
        emit('static volatile %s %s;' % (tn, ', '.join('%s%d = %s.0%s' % (letter, k, v, suffix) for k, v in enumerate(FP_VALUES))))
    for k, (v, ty, suffix) in enumerate(INT_VALUES):
        emit('static volatile %s i%d = %s%s;' % (ty, k, v, suffix))
    for line in statics:
        emit(line)
    emit('int main(void) {')
    emit('    int r;')
    for k, tn in enumerate(temps):
        emit('    %s g%d;' % (tn, k))
    for line in lines:
        emit(line)
    emit('    printf("\\n");')
    emit('    return 0;')
    emit('}')


# --- kr ----------------------------------------------------------------------------------------

# a parameter's type, what the default promotions make of it, an argument, and how the body reads it as a double
KR_TYPES = [('char', 'int', ['300', '-7', "'a'"], '(double)%s'), ('signed char', 'int', ['200', '-100'], '(double)%s'),
            ('unsigned char', 'int', ['300', '250'], '(double)%s'), ('short', 'int', ['70000', '-3'], '(double)%s'),
            ('unsigned short', 'int', ['70000', '65535'], '(double)%s'), ('int', None, ['-5', '123456'], '(double)%s'),
            ('unsigned', None, ['4000000000u', '7u'], '(double)%s'), ('long long', None, ['((1LL << 40) | 9)', '-2LL'], '(double)%s'),
            ('float', 'double', ['0.1f', '1.5f', '16777217.0f'], '(double)%s'), ('double', None, ['0.1', '2.5'], '%s'),
            ('long double', None, ['0.1L', '1.25L'], '(double)%s'), ('struct pt', None, ['pt'], '(double)(%s.x + %s.y)'),
            ('int *', None, ['&one'], '(double)*%s'), ('_Bool', 'int', ['5', '0'], '(double)%s')]


def kr_prog(count):
    """A prototype and an old-style definition of one function, in either order: called before the definition,
    after it and through a pointer; every call must find its arguments where the definition reads them."""
    emit('/* written by tests/host/cc1/gen.py kr: prototypes with old-style definitions, for cc1 against GCC */')
    emit('int printf(const char *fmt, ...);')
    emit('struct pt { int x, y; };')
    emit('static struct pt pt = { 3, 4 };')
    emit('static int one = 1;')
    calls = []
    for k in range(count):
        proto_first = rng.random() < 0.7
        ret = rng.choice(['double', 'double', 'float', 'long long', 'int', 'long double'])
        params, protos, args, terms = [], [], [], []
        for m in range(rng.randint(1, 6)):
            tn, promoted, values, read = rng.choice(KR_TYPES)
            # the prototype says the type as it is written (GCC's own rule, when the prototype is in sight first)
            # or as the promotions make it (the standard's, and the only one when the definition comes first)
            as_written = promoted is None or (proto_first and rng.random() < 0.6)
            params.append((tn, 'a%d' % m))
            protos.append(tn if as_written else promoted)
            args.append(rng.choice(values))
            terms.append('%s * %d' % (read.replace('%s', 'a%d' % m), m + 2))
        if rng.random() < 0.4:
            order = list(range(len(params)))
            rng.shuffle(order)                   # the declarations need not come in the parameters' order
        else:
            order = range(len(params))
        proto = '%s f%d(%s);' % (ret, k, ', '.join(protos))
        # an int cannot hold every sum: a millionth of it can
        body = '%s f%d(%s) %s { return (%s)((%s)%s); }' % (ret, k, ', '.join(n for _, n in params),
                                                         ' '.join('%s %s;' % params[i] for i in order), ret, ' + '.join(terms),
                                                         ' / 1048576' if ret == 'int' else '')
        call = 'f%d(%s)' % (k, ', '.join(args))
        if proto_first:
            emit(proto)
            emit('static double before%d(void) { return (double)%s; }' % (k, call))
            emit(body)
            calls.append('printf("%d: %%.17g %%.17g", before%d(), (double)%s);' % (k, k, call))
        else:
            emit(body)
            emit(proto)
            calls.append('printf("%d: %%.17g", (double)%s);' % (k, call))
        emit('static %s (*p%d)(%s) = f%d;' % (ret, k, ', '.join(protos), k))
        calls.append('printf(" %%.17g\\n", (double)p%d(%s));' % (k, ', '.join(args)))
    emit('int main(void) {')
    for line in calls:
        emit('    ' + line)
    emit('    return 0;')
    emit('}')


# --- scope -------------------------------------------------------------------------------------

# a parameter's type and how the body reads it as a double; every one is a type the default promotions leave
# alone, so "R f();" goes with the prototype
SCOPE_TYPES = [('int', '(double)%s'), ('unsigned', '(double)%s'), ('long long', '(double)%s'), ('double', '%s'),
               ('long double', '(double)%s'), ('const char *', '(double)%s[0]')]


def scope_prog(count):
    """Functions and objects declared again inside blocks, with a prototype or a size and without: the later
    declaration has the composite type of those in sight (C99 6.2.7p4), so a prototype in an enclosing block or
    at file scope goes on converting the arguments after "R f();", and an array's size stays known after
    "extern int a[];". Every call here has a prototype in sight, every sizeof a size."""
    emit('/* written by tests/host/cc1/gen.py scope: declarations with linkage inside blocks, for cc1 against GCC */')
    emit('int printf(const char *fmt, ...);')
    calls = []
    for k in range(count):
        if rng.random() < 0.7:
            # a function
            ret = rng.choice(['double', 'long long', 'int', 'long double'])
            types = [rng.choice(SCOPE_TYPES) for _ in range(rng.randint(1, 4))]
            proto = '%s f%d(%s)' % (ret, k, ', '.join(t for t, _ in types))
            old = '%s f%d()' % (ret, k)
            body = '%s f%d(%s) { return (%s)(%s); }' % (
                ret, k, ', '.join('%s a%d' % (t, m) for m, (t, _) in enumerate(types)), ret,
                ' + '.join('%s * %d' % (read.replace('%s', 'a%d' % m), m + 2) for m, (_, read) in enumerate(types)))
            # integers for every arithmetic parameter: only a prototype in sight makes a double or a long long of them
            args = ', '.join('"%c"' % rng.choice('abcxyz') if t == 'const char *' else str(rng.randint(1, 90)) for t, _ in types)
            before = rng.choice(['definition', 'prototype', 'nothing', 'nothing'])
            if before == 'definition':
                emit(body)
            elif before == 'prototype':
                emit(proto + ';')
            seen = before != 'nothing'            # a prototype is in sight
            depth = rng.randint(1, 4)
            text, close = '', ''
            for level in range(depth):
                decls = []
                for _ in range(rng.randint(0, 3) if seen or level else rng.randint(1, 3)):
                    decls.append(rng.choice([proto, old, old]))
                if not seen and level == 0 and proto not in decls:
                    decls[rng.randrange(len(decls))] = proto      # the outermost block gives the prototype then
                seen = seen or proto in decls
                extra = 'int z%d = %d; ' % (level, level) if rng.random() < 0.3 else ''
                text += '{ %s%s' % (extra, ''.join(d + '; ' for d in decls))
                close += ' }'
            # the innermost block calls; the function's own block returns what it kept
            emit('static double c%d(void) { double r = 0; %sr = (double)f%d(%s);%s return r; }' % (k, text, k, args, close))
            if before != 'definition':
                emit(body)
            calls.append('printf("%d: %%.17g\\n", c%d());' % (k, k))
        else:
            # an array
            n = rng.randint(2, 9)
            definition = 'int a%d[%d] = { %s };' % (k, n, ', '.join(str(rng.randint(-99, 99)) for _ in range(n)))
            sized, unsized = 'extern int a%d[%d]' % (k, n), 'extern int a%d[]' % k
            before = rng.random() < 0.4
            if before:
                emit(definition)
            seen = before
            depth = rng.randint(1, 4)
            text, close = '', ''
            for level in range(depth):
                decls = []
                for _ in range(rng.randint(0, 3) if seen or level else rng.randint(1, 3)):
                    decls.append(rng.choice([sized, unsized, unsized]))
                if not seen and level == 0 and sized not in decls:
                    decls[rng.randrange(len(decls))] = sized
                seen = seen or sized in decls
                text += '{ %s' % ''.join(d + '; ' for d in decls)
                close += ' }'
            emit('static int c%d(void) { int r = 0; %sr = (int)sizeof a%d * 1000 + a%d[%d];%s return r; }'
                 % (k, text, k, k, rng.randrange(n), close))
            if not before:
                emit(definition)
            calls.append('printf("%d: %%d\\n", c%d());' % (k, k))
    emit('int main(void) {')
    for line in calls:
        emit('    ' + line)
    emit('    return 0;')
    emit('}')


def main():
    modes = {'init': init_prog, 'layout': layout_prog, 'big': big_prog, 'cmp': cmp_prog, 'kr': kr_prog, 'scope': scope_prog}
    if len(sys.argv) != 4 or sys.argv[1] not in modes:
        sys.stderr.write('usage: gen.py init|layout|big|cmp|kr|scope SEED COUNT\n')
        return 2
    rng.seed(int(sys.argv[2]))
    modes[sys.argv[1]](int(sys.argv[3]))
    sys.stdout.write('\n'.join(out) + '\n')
    return 0


if __name__ == '__main__':
    sys.exit(main())
