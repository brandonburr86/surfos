#!/usr/bin/env python3
"""The generated part of the assembler's corpus (tests/host/as/, test_as.c, oracle.py).

Nothing here knows an opcode. Each function writes lines of assembly:

  candidates()  every mnemonic of the dialect, with every suffix, against every kind of operand
                and every pair of kinds, valid or not. GNU as decides which lines are instructions;
                oracle.py keeps those as forms.s and checks that SurfOS's as refuses the rest.
  addr()        every shape of a memory operand: bases, indexes, scales, displacements at the
                edges of one byte.
  imm()         immediates at the edges of one, two and four bytes, into registers and memory.
  regs()        every register in every place an instruction's encoding puts one.

The lists are fixed and in a fixed order, so the files come out the same on every run.
"""

import sys

PROLOGUE = "\t.text\nback:\n\tnop\n#---\n"

# one operand of each kind an instruction can tell apart
KINDS = [
    "%bl", "%al", "%cl", "%bx", "%ax", "%dx", "%ebx", "%eax",
    "$1", "$3", "$100", "$-100", "$1000", "$100000", "$sym",
    "12(%ebx,%esi,4)", "sym",
    "%st", "%st(2)", "*%ebx", "*12(%ebx)", "%xmm1",
]

INT2 = ["mov", "movzb", "movzw", "movsb", "movsw", "lea", "xchg", "add", "adc", "sub", "sbb", "and", "or", "xor",
        "cmp", "test", "imul", "shl", "sal", "shr", "sar", "rol", "ror", "rcl", "rcr", "shld", "shrd", "bt", "bts",
        "btr", "btc", "bsf", "bsr", "xadd", "cmpxchg", "in", "out"]
INT1 = ["push", "pop", "inc", "dec", "neg", "not", "mul", "div", "idiv", "bswap"]
INT0 = ["cltd", "cwtl", "cbtw", "cwtd", "cdq", "cwde", "cbw", "cwd", "leave", "nop", "hlt", "cld", "std", "clc", "stc",
        "cmc", "cli", "sti", "sahf", "lahf", "int3", "into", "iret", "ud2", "cpuid", "rdtsc", "ret", "pusha", "popa",
        "pushf", "popf", "pushal", "popal", "pushfl", "popfl", "pushfw", "popfw",
        "movsb", "movsw", "movsl", "cmpsb", "cmpsw", "cmpsl", "stosb", "stosw", "stosl", "lodsb", "lodsw", "lodsl",
        "scasb", "scasw", "scasl", "movs", "stos", "fwait", "wait"]
PREFIXED = ["rep movsb", "rep movsw", "rep movsl", "rep stosb", "rep stosw", "rep stosl", "repe cmpsb", "repz cmpsl",
            "repne scasb", "repnz scasl", "rep; movsb", "lock incl (%ebx)", "lock xaddl %eax, (%ebx)", "rep",
            "lock incw (%ebx)", "repe cmpsw", "rep lodsw", "lock addw $1000, (%ebx)"]
CC = ["o", "no", "b", "c", "nae", "nb", "nc", "ae", "e", "z", "ne", "nz", "be", "na", "nbe", "a", "s", "ns", "p", "pe",
      "np", "po", "l", "nge", "nl", "ge", "le", "ng", "nle", "g"]
JUMPS = ["jmp", "call"] + ["j" + c for c in CC]
SHORT = ["jecxz", "loop", "loope", "loopz", "loopne", "loopnz"]       # one byte of reach: a label on their own line
TARGETS = ["back", "sym", "sym+4", "*%ebx", "*%bx", "*12(%ebx)", "*sym", "*sym(,%eax,4)", "%ebx", "$1", "0x1234"]

X87_ARITH = ["fadd", "fmul", "fsub", "fsubr", "fdiv", "fdivr"]
X87 = (["fld", "fst", "fstp", "fild", "fist", "fistp", "fcom", "fcomp", "fucom", "fucomp", "fxch", "ffree"] +
       X87_ARITH + [m + "p" for m in X87_ARITH] +
       ["fiadd", "fimul", "ficom", "ficomp", "fisub", "fisubr", "fidiv", "fidivr",
        "fnstsw", "fstsw", "fnstcw", "fstcw", "fldcw", "fnstenv", "fstenv", "fldenv", "fnsave", "fsave", "frstor",
        "fbld", "fbstp"])
X87_0 = ["fcompp", "fucompp", "ftst", "fxam", "fchs", "fabs", "fld1", "fldl2t", "fldl2e", "fldpi", "fldlg2", "fldln2",
         "fldz", "f2xm1", "fyl2x", "fptan", "fpatan", "fxtract", "fprem1", "fdecstp", "fincstp", "fprem", "fyl2xp1",
         "fsqrt", "fsincos", "frndint", "fscale", "fsin", "fcos", "fnop", "fninit", "finit", "fnclex", "fclex"]
X87_OPS = ["", "%st", "%st(2)", "%st(0)", "12(%ebx,%esi,4)", "sym", "%ax", "%eax", "$1",
           "%st, %st(2)", "%st(2), %st", "%st, %st", "%st(1), %st(2)", "%st, %st(0)"]
X87_SUF = ["", "s", "l", "t", "ll", "q"]

SSE = ["movups", "movsd", "addsd", "subsd", "mulsd", "divsd", "sqrtsd", "cvttsd2si", "cvtsi2sd", "stmxcsr", "ldmxcsr"]
SSE_OPS = ["%xmm1, %xmm2", "12(%ebx), %xmm3", "%xmm4, 12(%ebx)", "%xmm5, %eax", "12(%ebx), %eax", "%eax, %xmm6",
           "12(%ebx)", "%xmm1", "%eax"]


def candidates():
    out = []
    for m in INT2 + INT1:
        for suf in ["", "b", "w", "l"]:
            out.append("\t%s%s" % (m, suf))
            for a in KINDS:
                out.append("\t%s%s %s" % (m, suf, a))
                for b in KINDS:
                    out.append("\t%s%s %s, %s" % (m, suf, a, b))
    for m in ["imul", "shld", "shrd"]:
        for suf in ["", "w", "l"]:
            for a in ["$1", "$3", "$100", "$-100", "$1000", "$100000", "$sym", "%cl", "%ebx"]:
                for b in ["%bl", "%bx", "%ebx", "%eax", "12(%ebx,%esi,4)", "sym"]:
                    for c in ["%bl", "%bx", "%ax", "%ebx", "%eax", "12(%ebx,%esi,4)"]:
                        out.append("\t%s%s %s, %s, %s" % (m, suf, a, b, c))
    for m in INT0:
        out.append("\t" + m)
    for m in PREFIXED:
        out.append("\t" + m)
    for m in ["ret", "int", "enter"]:
        for a in ["$0", "$1", "$3", "$4", "$128", "$255", "$256", "$65535", "$65536", "$-1", "%eax", "$4, $1",
                  "$65535, $31", "$1, $sym"]:
            out.append("\t%s %s" % (m, a))
    for m in JUMPS:
        out.append("\t" + m)
        for t in TARGETS:
            out.append("\t%s %s" % (m, t))
    for m in SHORT:
        out.append("\t" + m)
        for t in ["1b", "1f", "sym", "%ebx", "*%ebx", "$1"]:
            out.append("1:\t%s %s ; 1:" % (m, t))
    for c in CC:
        out.append("\tset" + c)
        for a in ["%bl", "%ah", "%bx", "%ebx", "12(%ebx,%esi,4)", "sym", "$1"]:
            out.append("\tset%s %s" % (c, a))
    for m in X87:
        for suf in X87_SUF:
            for a in X87_OPS:
                out.append(("\t%s%s %s" % (m, suf, a)).rstrip())
    for m in X87_0:
        out.append("\t" + m)
        out.append("\t%s %%st(1)" % m)
    for m in SSE:
        for a in SSE_OPS:
            out.append("\t%s %s" % (m, a))
    return PROLOGUE + "\n".join(out) + "\n"


def addr():
    out = ["\t.text"]
    bases = [None, "eax", "ecx", "ebx", "esp", "ebp", "esi"]
    indexes = [None, "eax", "ebp", "esi", "edi"]
    disps = ["", "0", "1", "-128", "127", "128", "-129", "sym+4"]
    for base in bases:
        for index in indexes:
            for scale in ([None] if index is None else [None, 1, 2, 4, 8]):
                for disp in disps:
                    if base is None and index is None:
                        if disp == "":
                            continue
                        mem = disp
                    else:
                        mem = disp + "(" + ("%" + base if base else "")
                        if index:
                            mem += ",%" + index
                            if scale:
                                mem += ",%d" % scale
                        mem += ")"
                    out.append("\tmovl %s, %%edx" % mem)
    # the same shapes in other instructions' places for a memory operand
    for mem in ["(%ebx)", "8(%ebp)", "-200(%ebp,%ecx,4)", "sym", "sym-4(,%edi,8)", "(%esp)", "4(%esp)", "(%eax,%eax)",
                "0x12345678", "0x12345678(%edx)", "-0x80000000(%esi)", "0xffffffff(%esi)", "0xfffffff0(%esi)",
                "(%edi,%ebx,1)", "(4+4)(%eax)", "sym+8-4(%eax)", "(,%ecx,2)", "(,%ecx)", "0(%ebp,%ebp)", "1(,%ebp,8)"]:
        for ins in ["leal %s, %%eax", "movb %%cl, %s", "movw $1, %s", "addl $1000, %s", "incl %s", "pushl %s",
                    "fldl %s", "fstpt %s", "fildll %s", "call *%s", "jmp *%s", "imull $5, %s, %%esi", "sete %s",
                    "shll %%cl, %s", "movzbl %s, %%ecx", "cmpb $1, %s", "fnstcw %s", "xchgl %%ebx, %s",
                    "testl %%edi, %s"]:
            out.append("\t" + ins % mem)
    return "\n".join(out) + "\n"


def imm():
    out = ["\t.text"]
    values = ["0", "1", "-1", "127", "128", "-128", "-129", "255", "256", "0x7fff", "0x8000", "-0x8000", "0xff7f",
              "0xff80", "0xffff", "0x10000", "0x7fffffff", "0x80000000", "-0x80000000", "0xffffff7f", "0xffffff80",
              "0xffffffff", "sym", "sym+1", "sym-1", "'A", "(1<<4)|3"]
    ops = ["add", "or", "adc", "sbb", "and", "sub", "xor", "cmp", "mov", "test"]
    for v in values:
        for op in ops:
            for suf, acc, reg in [("b", "%al", "%bh"), ("w", "%ax", "%si"), ("l", "%eax", "%edi")]:
                for dst in [acc, reg, "8(%ebp)"]:
                    out.append("\t%s%s $%s, %s" % (op, suf, v, dst))
        for ins in ["pushl $%s", "pushw $%s", "push $%s", "imull $%s, %%ecx", "imulw $%s, %%cx", "imull $%s, 4(%%eax), %%ebx",
                    "shll $%s, %%eax", "rorb $%s, %%cl", "shldl $%s, %%eax, %%ebx", "btl $%s, %%eax"]:
            out.append("\t" + ins % v)
    return "\n".join(out) + "\n"


def regs():
    out = ["\t.text"]
    r32 = ["eax", "ecx", "edx", "ebx", "esp", "ebp", "esi", "edi"]
    r16 = ["ax", "cx", "dx", "bx", "sp", "bp", "si", "di"]
    r8 = ["al", "cl", "dl", "bl", "ah", "ch", "dh", "bh"]
    for names in [r32, r16, r8]:
        for a in names:
            for b in names:
                out.append("\tmov %%%s, %%%s" % (a, b))
                out.append("\txchg %%%s, %%%s" % (a, b))
                out.append("\ttest %%%s, %%%s" % (a, b))
    for a in r32 + r16:
        for ins in ["push %%%s", "pop %%%s", "inc %%%s", "dec %%%s", "mov $7, %%%s", "mov sym, %%%s", "mov %%%s, sym",
                    "lea 4(%%ebx), %%%s", "imul $9, %%%s", "bsf (%%eax), %%%s"]:
            out.append("\t" + ins % a)
    for a in r8:
        for ins in ["inc %%%s", "mov $7, %%%s", "mov sym, %%%s", "mov %%%s, sym", "sete %%%s", "movzbl %%%s, %%edx",
                    "movsbw %%%s, %%dx", "shl %%cl, %%%s", "add %%%s, (%%edi)"]:
            out.append("\t" + ins % a)
    for a in r32:
        for ins in ["bswap %%%s", "call *%%%s", "jmp *%%%s", "movl (%%%s), %%eax", "movl %%eax, 4(%%%s)",
                    "movl (%%%s,%%eax,2), %%ecx", "cvttsd2si %%xmm0, %%%s"]:
            out.append("\t" + ins % a)
        if a != "esp":
            out.append("\tmovl (%%ebx,%%%s,4), %%ecx" % a)
    for i in range(8):
        for ins in ["fld %%st(%d)", "fstp %%st(%d)", "fxch %%st(%d)", "fadd %%st(%d), %%st", "fadd %%st, %%st(%d)",
                    "fsubrp %%st, %%st(%d)", "fdivp %%st, %%st(%d)", "fucomp %%st(%d)", "ffree %%st(%d)"]:
            out.append("\t" + ins % i)
        out.append("\tmovsd %%xmm%d, %%xmm%d" % (i, 7 - i))
        out.append("\tmovups (%%eax), %%xmm%d" % i)
    return "\n".join(out) + "\n"


if __name__ == "__main__":
    which = sys.argv[1] if len(sys.argv) > 1 else ""
    table = {"candidates": candidates, "addr": addr, "imm": imm, "regs": regs}
    if which not in table:
        sys.exit("usage: gen.py candidates | addr | imm | regs")
    sys.stdout.write(table[which]())
