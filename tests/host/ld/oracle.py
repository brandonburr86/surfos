#!/usr/bin/env python3
"""The programs ld, ar and nm of SurfOS's C toolchain, as host tools, against GNU's.

    python3 tests/host/ld/oracle.py --tools build/O0/host/tc        (make unittest: unittest-tc-ld)

11/22/26 (the C toolchain, track ld). tests/host/test_ld.c drives the libraries from memory; this runs the three
programs as a person would, on files, from the repository's top:

  always, against the files kept in tests/host/ld/fix/ (objects GCC made, archives GNU's ar wrote, programs GNU's ld
  linked, what GNU's nm printed; mkfix.sh makes them):
    - ld links each kept program again, and elfcmp.py holds it to GNU's: addresses, bytes, symbols; -l and -L, -M,
      -e, -s; a failed link leaves the program that was there, and no half-written file beside it;
    - ar makes each kept archive again, the same bytes; lists, prints, extracts, deletes; a member whose name is a
      path is not written;
    - nm prints what GNU's nm printed;
    - the statuses: 0, 1 for what is in the files, 2 for a file that is not there or a mistake in the command;
    - an option is never taken for another (-export-dynamic is no entry), names from a file reach the terminal
      without their control characters, a library's member that is no i386 object is passed over with a warning;
    - the Makefile's TC_LD lines, run by make in a small makefile: the programs are linked again when the linker
      changes or the way of linking does (GNU's, SurfOS's, SurfOS's with the check: each to each), make -n changes
      nothing and says what make would do, TC_LD=0 is refused.

  where GNU's binutils for the i386 are installed (the build's Docker image; not the Mac), against the tools
  themselves, both ways:
    - GNU's ld links the kept objects now, and that program is the one SurfOS's ld links;
    - GNU's ar lists and GNU's ld links from an archive SurfOS's ar wrote; SurfOS's ar and ld read one GNU's ar
      writes now, and the two archives are the same bytes;
    - GNU's nm and readelf read a program SurfOS's ld linked: the same symbols, and no complaint;
    - a hundred random programs of sections of every kind (layouts.py), linked by both: the same programs.
  Without them this says so and checks the kept files only.

Exit status 0 when every check passes.
"""
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
FIX = os.path.join(HERE, 'fix')
sys.path.insert(0, HERE)
import elfcmp  # noqa: E402

checks = failures = 0


def check(ok, what):
    global checks, failures
    checks += 1
    if not ok:
        failures += 1
        print(f'FAIL oracle.py: {what}')
    return ok


def run(args, cwd=None):
    """(status, standard output's bytes, standard error's text)"""
    p = subprocess.run(args, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return p.returncode, p.stdout, p.stderr.decode('utf-8', 'replace')


def read(path):
    with open(path, 'rb') as f:
        return f.read()


MULTI = ['start.obj', 'm_main.obj', 'm_util.obj', 'm_strong.obj', 'm_asm.obj', 'liba1.lib', 'liba2.lib']
ORPHANS = ['o_start.obj', 'o_body.obj', 'o_more.obj']
# the kept program, ld's options, the inputs, and whether the objects have common symbols
LINKS = [
    ('multi-gc.gnu', ['--gc-sections'], MULTI, False),
    ('multi-all.gnu', [], MULTI, False),
    ('multi-entry.gnu', ['--gc-sections', '-e', 'other_entry'], MULTI, False),
    ('multi-strip.gnu', ['--gc-sections', '-s'], MULTI, False),
    ('orphans-gc.gnu', ['--gc-sections'], ORPHANS, False),
    ('orphans-all.gnu', [], ORPHANS, False),
    ('commons.gnu', ['--gc-sections'], ['o_start.obj', 'c_body.obj', 'c_more.obj'], True),
    ('edge-a.gnu', [], ['x_a.obj'], False),
    ('edge-b.gnu', [], ['x_b.obj'], False),
    ('edge-c.gnu', [], ['x_c.obj'], False),
    ('edge-d.gnu', [], ['x_d.obj'], False),
    ('edge-e.gnu', [], ['x_e.obj'], False),
    ('edge-f.gnu', [], ['x_f.obj'], False),
    ('hello.gnu', ['--gc-sections'], ['crt0.obj', 'hello.obj', 'libmini.lib'], False),
    ('say.gnu', ['--gc-sections'], ['s_start.obj', 's_main.obj', 'libsay.lib'], False),
    ('pad-a.gnu', [], ['x_pa.obj', 'x_z8.obj'], False),
    ('pad-b.gnu', [], ['x_pb.obj', 'x_z8.obj'], False),
    ('pull.gnu', [], ['k_main.obj', 'libk.lib'], False),
    ('entry.gnu', [], ['k_user.obj', 'libstart.lib'], False),
    ('biased.gnu', [], ['b_tab.obj'], False),
    # a common symbol and the libraries: never a function's member, a member that defines it as data, never a
    # library read before the common symbol; an archive with nothing in it
    ('com-fn.gnu', [], ['q_main.obj', 'libfn.lib'], False),
    ('com-kinds.gnu', [], ['q_kinds.obj', 'libkinds.lib'], False),
    ('lib-early.gnu', [], ['q_start.obj', 'libdef.lib', 'q_tent.obj'], False),
    ('lib-late.gnu', [], ['q_start.obj', 'q_tent.obj', 'libdef.lib'], False),
    ('lib-same.gnu', [], ['q_m3.obj', 'libdf.lib'], False),
    ('lib-before.gnu', [], ['q_m3.obj', 'libdef.lib', 'libf.lib'], False),
    ('lib-empty.gnu', [], ['q_start.obj', 'libempty.lib'], False),
    # a name that is new, weak or weakly defined when a library's member makes it common (three rows by three
    # libraries), the weak name from the library's own member (four orders), an indirect function's member;
    # common symbols under --gc-sections; sh_addralign of a .bss that starts at 0x...10
    ('weak-n1.gnu', [], ['r_wn.obj', 'libw1.lib'], False),
    ('weak-n2.gnu', [], ['r_wn.obj', 'libw2.lib'], False),
    ('weak-n3.gnu', [], ['r_wn.obj', 'libw3.lib'], False),
    ('weak-u1.gnu', [], ['r_wu.obj', 'libw1.lib'], False),
    ('weak-u2.gnu', [], ['r_wu.obj', 'libw2.lib'], False),
    ('weak-u3.gnu', [], ['r_wu.obj', 'libw3.lib'], False),
    ('weak-d1.gnu', [], ['r_wd.obj', 'libw1.lib'], False),
    ('weak-d2.gnu', [], ['r_wd.obj', 'libw2.lib'], False),
    ('weak-d3.gnu', [], ['r_wd.obj', 'libw3.lib'], False),
    ('same-1.gnu', [], ['r_mr.obj', 'libs1.lib'], False),
    ('same-2.gnu', [], ['r_mr.obj', 'libs2.lib'], False),
    ('same-3.gnu', [], ['r_mr.obj', 'libs3.lib'], False),
    ('same-4.gnu', [], ['r_mr.obj', 'libs4.lib'], False),
    ('com-ifunc.gnu', [], ['r_m.obj', 'libifn.lib'], False),
    ('gc-unused.gnu', ['--gc-sections'], ['r_u.obj'], False),
    ('gc-commons.gnu', ['--gc-sections'], ['r_u4.obj', 'r_u2.obj', 'r_u3.obj'], False),
    ('balign.gnu', [], ['r_al.obj'], False),
    # the layout's corners: a hole of whole pages, writable code, read-only zeroes
    ('gap.gnu', [], ['q_gap.obj'], False),
    ('wcode.gnu', [], ['q_wx.obj'], False),
    ('rozero.gnu', [], ['q_rz.obj'], False),
]
# GNU's ld reads a library once, where it stands; SurfOS's searches the libraries again for what is still undefined.
# These programs' two libraries need each other, so GNU's ld is given them as a group; every other program is given
# to both linkers as the same line, in the same order.
GROUPED = ('multi-gc.gnu', 'multi-all.gnu', 'multi-entry.gnu', 'multi-strip.gnu')
A1 = ['l_a', 'l_unused', 'l_c', 'a_very_long_member_name_indeed']


def fix(name):
    return os.path.join(FIX, name)


def kept_files(tools, tmp):
    ld, ar, nm = (os.path.join(tools, t) for t in ('ld', 'ar', 'nm'))

    # ld: each kept program again
    for gnu, opts, inputs, commons in LINKS:
        out = os.path.join(tmp, gnu + '.ours')
        r, _, err = run([ld] + opts + ['-o', out] + [fix(i) for i in inputs])
        if check(r == 0 and not err, f'ld {gnu}: status {r}: {err}'):
            bad = elfcmp.compare(fix(gnu), out, commons)
            check(not bad, f'ld {gnu}: ' + '; '.join(bad[:4]))
    # the names GNU's script would define: names.gnu was linked with src/names.ld
    out = os.path.join(tmp, 'names.ours')
    r, _, err = run([ld, '-o', out, fix('n_start.obj')])
    check(r == 0 and not elfcmp.compare(fix('names.gnu'), out), f'ld names: status {r}: {err}')

    # the start file from a library that comes first on the line, as GNU's ld links it
    out = os.path.join(tmp, 'entry-first.ours')
    r, _, err = run([ld, '-o', out, fix('libstart.lib'), fix('k_user.obj')])
    check(r == 0 and not err and not elfcmp.compare(fix('entry-first.gnu'), out), f'ld entry-first: status {r}: {err}')

    # -L and -l, joined and apart; -o joined; -M; and GNU's spellings that mean nothing new here
    lib = os.path.join(tmp, 'lib')
    os.mkdir(lib)
    shutil.copy(fix('liba1.lib'), os.path.join(lib, 'liba1.a'))
    shutil.copy(fix('liba2.lib'), os.path.join(lib, 'liba2.a'))
    out = os.path.join(tmp, 'multi-l')
    objs = [fix(i) for i in MULTI[:5]]
    r, text, err = run([ld, '-m', 'elf_i386', '-nostdlib', '-static', '--gc-sections', '-M', '-o' + out] + objs +
                       ['-la1', '-l', 'a2', '-L', os.path.join(tmp, 'nowhere'), '-L' + lib])
    check(r == 0 and not err and not elfcmp.compare(fix('multi-gc.gnu'), out), f'ld -l: status {r}: {err}')
    check(b'entry _start at 0x40000000' in text and b'liba1.a(l_a.o)' in text and b'left out' in text, 'ld -M: the map')
    r, _, err = run([ld, '-o', out] + objs + ['-la1', '-lnone', '-L', lib])
    check(r == 2 and 'cannot find -lnone' in err, f'ld -lnone: status {r}: {err}')
    r, _, err = run([ld, '--gc-sections', '-Ttext', '0x50000000', '-o', os.path.join(tmp, 'moved')] + objs + ['-L', lib,
                    '-la1', '-la2'])
    check(r == 0 and elfcmp.Elf(os.path.join(tmp, 'moved')).entry == 0x50000000, f'ld -Ttext: status {r}: {err}')

    # a link that fails leaves the program that was there, and nothing beside it
    before = read(out)
    r, _, err = run([ld, '-o', out] + objs + [fix('e_undef.obj'), '-L', lib, '-la1', '-la2'])
    check(r == 1 and "undefined reference to 'missing_function'" in err and "in function 'needs_missing'" in err,
          f'ld undefined: status {r}: {err}')
    check(read(out) == before and not [n for n in os.listdir(tmp) if n.endswith('.tmp')],
          'ld: a failed link changed the program, or left a file')
    r, _, err = run([ld, '-o', out] + objs + [fix('e_dup.obj'), '-L', lib, '-la1', '-la2'])
    check(r == 1 and "multiple definition of 'pick'" in err and 'm_main.obj' in err and 'e_dup.obj' in err,
          f'ld twice: status {r}: {err}')
    for args, words in (([os.path.join(tmp, 'not-there.o')], 'not-there.o'), (['-T', 'x.ld', objs[0]], 'no linker scripts'),
                        (['-r', objs[0]], '-r'), (['--frobnicate', objs[0]], 'unknown option --frobnicate'), ([], 'usage'),
                        (['-m', 'elf_x86_64', objs[0]], 'only elf_i386'), (['-Ttext', 'soon', objs[0]], 'no address'),
                        (['-o'], 'needs a value'),
                        # an option is never taken for another: none of these is an entry, an output or a library
                        (['-export-dynamic', objs[0]], 'unknown option -export-dynamic'),
                        (['-emit-relocs', objs[0]], 'unknown option -emit-relocs'),
                        (['-oformat=binary', objs[0]], 'unknown option -oformat=binary'),
                        (['-z', 'noexecstack', objs[0]], 'unknown option -z'),
                        (['-Map=x.map', objs[0]], 'unknown option -Map=x.map'),
                        (['--entry'], 'needs a value')):
        r, _, err = run([ld] + args)
        check(r == 2 and words in err, f'ld {args}: status {r}: {err}')
    check(not os.path.exists('xport-dynamic') and not os.path.exists('format=binary'), 'ld wrote a file for an option')
    # what a link line for GNU's ld carries for a static i386 program: taken, and the program is the same
    out = os.path.join(tmp, 'multi-gnu-line')
    r, _, err = run([ld, '-melf_i386', '-static', '--no-undefined', '--gc-sections', '-o', out] + objs +
                    ['--start-group', fix('liba1.lib'), fix('liba2.lib'), '--end-group'])
    check(r == 0 and not err and read(out) == read(os.path.join(tmp, 'multi-gc.gnu.ours')), f"ld with GNU's words: {r} {err}")
    for entry in (['-e', 'other_entry'], ['-eother_entry'], ['--entry=other_entry'], ['-entry', 'other_entry'],
                  ['--entry', 'other_entry']):
        r, _, err = run([ld, '--gc-sections', '-o', out] + entry + objs + [fix('liba1.lib'), fix('liba2.lib')])
        check(r == 0 and read(out) == read(os.path.join(tmp, 'multi-entry.gnu.ours')), f'ld {entry}: {r} {err}')
    # a library member that is no i386 object is passed over with a warning that names it
    mixed = os.path.join(tmp, 'foreign.a')
    for n in ('l_a', 'l_c', 'e_x64'):
        shutil.copy(fix(n + '.obj'), os.path.join(tmp, n + '.o'))
    r, _, err = run([ar, 'rc', mixed, os.path.join(tmp, 'l_a.o'), os.path.join(tmp, 'e_x64.o'), os.path.join(tmp, 'l_c.o')])
    check(r == 0 and 'e_x64.o: warning: left out of the index: not a 32-bit little-endian ELF file' in err, f'ar of a foreign object: {r} {err}')
    r, _, err = run([ld, '--gc-sections', '-o', out] + objs + [mixed, fix('liba2.lib')])
    check(r == 0 and 'foreign.a(e_x64.o): warning: passed over' in err and err.count('\n') == 1 and
          read(out) == read(os.path.join(tmp, 'multi-gc.gnu.ours')), f'ld with a foreign member: {r} {err}')
    # one that says it is an i386 object and is cut short is an error that names it, and no program is written
    with open(os.path.join(tmp, 'cut.o'), 'wb') as f:
        f.write(read(fix('l_unused.obj'))[:300])
    broken = os.path.join(tmp, 'broken.a')
    r, _, err = run([ar, 'rc', broken, os.path.join(tmp, 'l_a.o'), os.path.join(tmp, 'cut.o'), os.path.join(tmp, 'l_c.o')])
    check(r == 0 and 'cut.o: warning: left out of the index' in err, f'ar of a damaged object: {r} {err}')
    gone = os.path.join(tmp, 'never-written')
    r, _, err = run([ld, '--gc-sections', '-o', gone] + objs + [broken, fix('liba2.lib')])
    check(r == 1 and 'broken.a(cut.o): error: ' in err and not os.path.exists(gone), f'ld with a damaged member: {r} {err}')
    # an archive with nothing in it, as -lm: a library that gives nothing
    with open(os.path.join(lib, 'libm.a'), 'wb') as f:
        f.write(b'!<arch>\n')
    r, _, err = run([ld, '--gc-sections', '-o', out] + objs + ['-L', lib, '-la1', '-la2', '-lm'])
    check(r == 0 and not err and read(out) == read(os.path.join(tmp, 'multi-gc.gnu.ours')), f'ld -lm, an empty library: {r} {err}')
    r, text, err = run([ar, 't', os.path.join(lib, 'libm.a')])
    check(r == 0 and text == b'' and not err, f'ar t of an empty archive: {r} {err}')
    r, text, err = run([nm, os.path.join(lib, 'libm.a')])
    check(r == 0 and text == b'', f'nm of an empty archive: {r} {err}')
    # the manual page names every option ld takes, and ld refuses what the page does not name
    page = read(os.path.join(HERE, '..', '..', '..', 'rootfs', 'man', 'ld.txt')).decode()
    for option in ('-o', '-e', '--entry', '--entry=', '-entry', '-entry=', '-s', '--strip-all', '--gc-sections',
                   '--no-gc-sections', '-Ttext', '-Ttext=', '-M', '--print-map', '-L', '-l', '-m elf_i386', '-melf_i386',
                   '-nostdlib', '-static', '--no-undefined', '--start-group', '--end-group', '-(', '-)', '-r',
                   '--relocatable'):
        check(option in page, f'rootfs/man/ld.txt does not name {option}')
    for option in ('--strip-all', '--print-map', '--no-gc-sections', '-(', '-)'):
        r, _, err = run([ld, option, '--gc-sections', '-o', out] + objs + [fix('liba1.lib'), fix('liba2.lib')])
        check(r == 0 and 'unknown option' not in err, f'ld {option}: {r} {err}')
    for option in ('--strip-debug', '-S', '-x', '--whole-archive', '-shared', '-pie', '-N', '--relocatable'):
        r, _, err = run([ld, option, '-o', gone] + objs + [fix('liba1.lib'), fix('liba2.lib')])
        check(r == 2 and option in err and not os.path.exists(gone), f'ld {option} was taken: {r} {err}')

    # ar: each kept archive again, the same bytes
    work = os.path.join(tmp, 'ar')
    os.mkdir(work)
    for n in A1 + ['l_b']:
        shutil.copy(fix(n + '.obj'), os.path.join(work, n + '.o'))
    with open(os.path.join(work, 'notes.txt'), 'w') as f:
        f.write('a text file in a library\n')
    with open(os.path.join(work, 'odd.txt'), 'w') as f:
        f.write('odd')
    r, text, err = run([ar, 'rcv', 'a1.a'] + [n + '.o' for n in A1], cwd=work)
    check(r == 0 and not err and read(os.path.join(work, 'a1.a')) == read(fix('liba1.lib')), f'ar rc liba1: {r} {err}')
    check(text == ''.join(f'a - {n}.o\n' for n in A1).encode(), 'ar rcv: what it says')
    r, _, err = run([ar, '-r', 'a2.a', 'l_unused.o', os.path.join(work, 'l_b.o')], cwd=work)
    check(r == 0 and err == 'ar: creating a2.a\n' and read(os.path.join(work, 'a2.a')) == read(fix('liba2.lib')),
          f'ar r liba2: {r} {err}')
    r, _, err = run([ar, 'rcs', 'mixed.a', 'notes.txt', 'l_a.o', 'odd.txt', A1[3] + '.o'], cwd=work)
    check(r == 0 and read(os.path.join(work, 'mixed.a')) == read(fix('mixed.lib')), f'ar rcs mixed: {r} {err}')
    shutil.copy(fix('noindex.lib'), os.path.join(work, 'n.a'))
    r, _, err = run([ar, 's', 'n.a'], cwd=work)
    check(r == 0 and read(os.path.join(work, 'n.a')) == read(fix('liba1.lib')), f'ar s: {r} {err}')
    r, text, err = run([ar, 't', 'a1.a'], cwd=work)
    check(r == 0 and text == ''.join(f'{n}.o\n' for n in A1).encode(), f'ar t: {r} {err}')
    r, text, err = run([ar, 'tv', 'mixed.a', 'odd.txt'], cwd=work)
    check(r == 0 and text == b'rw-r--r-- 0/0      3 Jan  1 00:00 1970 odd.txt\n', f'ar tv: {r} {text!r}')
    r, text, err = run([ar, 'p', 'mixed.a', 'notes.txt', 'odd.txt'], cwd=work)
    check(r == 0 and text == b'a text file in a library\nodd', f'ar p: {r} {text!r}')
    out = os.path.join(work, 'out')
    os.mkdir(out)
    r, text, err = run([ar, 'xv', os.path.join(work, 'mixed.a')], cwd=out)
    check(r == 0 and text == f'x - notes.txt\nx - l_a.o\nx - odd.txt\nx - {A1[3]}.o\n'.encode(), f'ar xv: {r} {err}')
    check(sorted(os.listdir(out)) == sorted(['notes.txt', 'l_a.o', 'odd.txt', A1[3] + '.o']) and
          read(os.path.join(out, 'l_a.o')) == read(fix('l_a.obj')) and read(os.path.join(out, 'odd.txt')) == b'odd',
          'ar x: the files')
    with open(os.path.join(out, 'odd.txt'), 'w') as f:
        f.write('mine')
    r, _, err = run([ar, 'x', os.path.join(work, 'mixed.a'), 'odd.txt'], cwd=out)     # over a file that is there
    check(r == 0 and read(os.path.join(out, 'odd.txt')) == b'odd' and len(os.listdir(out)) == 4, f'ar x again: {r} {err}')
    r, text, err = run([ar, 'dv', 'a1.a', 'l_unused.o'], cwd=work)
    check(r == 0 and text == b'd - l_unused.o\n', f'ar dv: {r} {err}')
    r, text, _ = run([ar, 't', 'a1.a'], cwd=work)
    check(text == f'l_a.o\nl_c.o\n{A1[3]}.o\n'.encode(), 'ar d: what is left')
    before = read(os.path.join(work, 'a1.a'))
    r, _, err = run([ar, 'd', 'a1.a', 'l_c.o', 'not-there.o'], cwd=work)
    check(r == 1 and 'no member not-there.o' in err and read(os.path.join(work, 'a1.a')) == before, f'ar d missing: {r} {err}')
    r, _, err = run([ar, 'x', 'a1.a', 'not-there.o'], cwd=work)
    check(r == 1 and 'no member not-there.o' in err, f'ar x missing: {r} {err}')
    r, _, err = run([ar, 't', 'none.a'], cwd=work)
    check(r == 2 and 'none.a' in err, f'ar t none: {r} {err}')
    r, _, err = run([ar, 'rc', 'x.a', 'not-there.o'], cwd=work)
    check(r == 2 and not os.path.exists(os.path.join(work, 'x.a')), f'ar r of no file: {r} {err}')
    for args in (['t'], ['q', 'a1.a'], ['rd', 'a1.a'], ['ru', 'a1.a', 'l_a.o'], ['m', 'a1.a'], []):
        r, _, err = run([ar] + args, cwd=work)
        check(r == 2 and 'usage' in err, f'ar {args}: status {r}: {err}')
    r, _, err = run([ar, 'rcsD', 'd.a', 'l_a.o'], cwd=work)                             # D: taken, since it is how ar works
    check(r == 0 and not err, f'ar rcsD: {r} {err}')
    # a member's name with an escape sequence in it: listed, and said, with the escape written out
    esc = b'!<arch>\n' + b'ctl\x1b[2Jx/'.ljust(16) + b'0           0     0     644     4         `\nevil'
    with open(os.path.join(work, 'esc.a'), 'wb') as f:
        f.write(esc)
    for args in (['t'], ['tv'], ['pv'], ['x']):
        r, text, err = run([ar] + args + ['esc.a'], cwd=work)
        check(b'\x1b' not in text and '\x1b' not in err and (b'ctl\\x1b[2Jx' in text or 'ctl\\x1b[2Jx' in err),
              f'ar {args} of an escape in a name: {text!r} {err!r}')
    r, text, err = run([nm, 'esc.a'], cwd=work)
    check(b'\x1b' not in text and '\x1b' not in err, 'nm of an escape in a name')
    # U+009B, the escape sequence's start in one character, in a member's name: written out too, and never a file
    csi = b'!<arch>\n' + 'm\u009b2Jx/'.encode('utf-8').ljust(16) + b'0           0     0     644     4         `\nevil'
    with open(os.path.join(work, 'csi.a'), 'wb') as f:
        f.write(csi)
    for args in (['t'], ['tv'], ['pv'], ['xv']):
        r, text, err = run([ar] + args + ['csi.a'], cwd=work)
        check(b'\x9b' not in text and '\x9b' not in err and (b'm\\xc2\\x9b2Jx' in text or 'm\\xc2\\x9b2Jx' in err),
              f'ar {args} of U+009B in a name: {text!r} {err!r}')
    check(not [n for n in os.listdir(work) if '\x9b' in n], 'ar x wrote a file named with U+009B')
    # and a name in UTF-8 goes through as it is
    utf = b'!<arch>\n' + 'caf\u00e9.txt/'.encode('utf-8').ljust(16) + b'0           0     0     644     4         `\ngood'
    with open(os.path.join(work, 'utf.a'), 'wb') as f:
        f.write(utf)
    r, text, err = run([ar, 't', 'utf.a'], cwd=work)
    check(r == 0 and text == 'caf\u00e9.txt\n'.encode('utf-8'), f'ar t of a UTF-8 name: {text!r} {err!r}')
    # a member whose name is a path is never written, and the others are
    evil = b'!<arch>\n//' + b' ' * 46 + b'18        `\n' + b'../../escaped.txt/'.ljust(18, b'\n')
    evil += b'/0              0           0     0     644     4         `\nevil'
    evil += b'good.txt/       0           0     0     644     4         `\ngood'
    with open(os.path.join(work, 'evil.a'), 'wb') as f:
        f.write(evil)
    deep = os.path.join(work, 'deep', 'er')
    os.makedirs(deep)
    r, text, err = run([ar, 'x', os.path.join(work, 'evil.a')], cwd=deep)
    check(r == 1 and 'is not written' in err and os.listdir(deep) == ['good.txt'] and
          not os.path.exists(os.path.join(work, 'escaped.txt')), f'ar x of a path: {r} {err} {os.listdir(deep)}')

    # what the smoke test links on SurfOS is these kept files
    share = os.path.join(HERE, '..', '..', '..', 'rootfs', 'share', 'ld')
    for copy, kept in (('start.obj', 's_start.obj'), ('main.obj', 's_main.obj'), ('libsay.a', 'libsay.lib')):
        check(read(os.path.join(share, copy)) == read(fix(kept)), f'rootfs/share/ld/{copy} is not tests/host/ld/fix/{kept}')

    # nm: what GNU's nm printed
    for name in ('m_main.obj', 'm_asm.obj', 'c_body.obj', 'b_tab.obj', 'liba1.lib', 'multi-gc.gnu'):
        for opt in ('', '-g', '-u', '-n'):
            r, text, err = run([nm] + ([opt] if opt else []) + [fix(name)])
            check(r == 0 and text == read(fix(name + '.nm' + opt)), f'nm {opt} {name}: status {r}: {err}')
    r, text, err = run([nm, fix('l_a.obj'), fix('l_b.obj')])
    check(r == 0 and text.startswith(b'\n' + fix('l_a.obj').encode() + b':\n') and b'l_b.obj:\n' in text, 'nm of two files')
    r, _, err = run([nm, fix('multi-strip.gnu')])
    check(r == 0 and 'no symbols' in err, f'nm of a stripped program: {r} {err}')
    r, _, err = run([nm, fix('m_main.obj.nm')])
    check(r == 1 and 'neither an object' in err, f'nm of text: {r} {err}')
    r, _, err = run([nm, os.path.join(tmp, 'not-there')])
    check(r == 2, f'nm of no file: {r} {err}')
    r, _, err = run([nm, '-z', fix('l_a.obj')])
    check(r == 2 and 'usage' in err, f'nm -z: {r} {err}')


TOY = '''BUILD = {b}
PYTHON = python3
LD = gnu-ld
USER_PROGS = p1 p2
USER_BINS = $(USER_PROGS:%=$(BUILD)/user/bin/%)
all: $(USER_BINS)
FORCE:
$(BUILD)/user/bin/%: {d}/src.o
\t@mkdir -p $(dir $@)
\t@echo "$(LD) $<" > $@
$(BUILD)/host/tc/ld: {d}/link.c
\t@mkdir -p $(dir $@)
\t@cp $< $@
'''


def tcld_switch(tmp):
    """The Makefile's TC_LD lines, run by make itself in a small makefile whose "linking" writes who linked: the
    lines are taken out of the real Makefile, so it is those that are tested. make runs in a folder of its own
    with empty files for tcld.py and elfcmp.py, so that nothing here rests on when the real ones were last
    changed."""
    if not shutil.which('make'):
        print('oracle.py: no make here: the TC_LD switch is not checked')
        return
    text = open(os.path.join(HERE, '..', '..', '..', 'Makefile'), encoding='utf-8').read()
    block = text[text.index('TCLD_STAMP = '):text.index("# (the end of TC_LD's block")]
    d = os.path.join(tmp, 'mk')
    b = os.path.join(d, 'b')
    os.makedirs(os.path.join(d, 'tests', 'host', 'ld'))
    for name in ('src.o', 'link.c', 'tests/host/ld/tcld.py', 'tests/host/ld/elfcmp.py'):
        open(os.path.join(d, name), 'w').close()
    toy = os.path.join(d, 'toy.mk')
    with open(toy, 'w') as f:
        f.write(TOY.format(b=b, d=d) + block)
    p1, stamp, tc = os.path.join(b, 'user/bin/p1'), os.path.join(b, 'user/bin/.linked-by-tc-ld'), os.path.join(b, 'host/tc/ld')
    said = lambda: open(p1).read()
    word = lambda: open(stamp).read()

    def make(*more):
        """make, some time after whatever was made before: every file is first made 100 seconds older, so that
        nothing here rests on two files written within one tick of a file system's clock"""
        for folder, _, names in os.walk(d):
            for name in names:
                path = os.path.join(folder, name)
                when = os.stat(path).st_mtime - 100
                os.utime(path, (when, when))
        return run(['make', '-f', toy] + list(more), cwd=d)

    def make_at_once(*more):
        """make, with every file's time the same whole second: what a file system or a make that keeps whole
        seconds sees when one build follows another at once. Nothing may rest on which file is newer."""
        for folder, _, names in os.walk(d):
            for name in names:
                os.utime(os.path.join(folder, name), (1700000000, 1700000000))
        return run(['make', '-f', toy] + list(more), cwd=d)

    def linked():
        return os.stat(p1).st_mtime

    def state():
        return (said(), word(), linked(), sorted(os.listdir(os.path.dirname(p1))))

    r, _, err = make()
    check(r == 0 and said() == f'gnu-ld {d}/src.o\n' and not os.path.exists(stamp), f'TC_LD: the default build: {r} {err} {said()!r}')
    r, out, err = make('-n')
    check(r == 0 and b'user/bin/p' not in out and not os.path.exists(stamp), f'make -n in a tree that never used TC_LD: {out!r}')
    r, _, err = make('TC_LD=1')
    check(r == 0 and 'tcld.py' in said() and '--check' not in said() and said().endswith(f'host/tc/ld -- {d}/src.o\n') and
          word() == 'tc-ld\n', f'TC_LD=1: {r} {err} {said()!r}')
    r, _, err = make('TC_LD=1')
    was = linked()
    r, _, err = make('TC_LD=1')                         # nothing changed: nothing is linked
    check(r == 0 and linked() == was - 100, f'TC_LD=1 links again every time: {r} {err}')
    # the linker changes: the programs are linked again (they depend on it, not only on its being there)
    os.utime(os.path.join(d, 'link.c'), None)
    was = linked()
    r, _, err = make('TC_LD=1')
    check(r == 0 and linked() > was, f'TC_LD=1: a changed linker did not link the programs again: {r} {err}')
    # make -n says what make would do, and changes nothing: nothing to link the same way again,
    before = state()
    r, out, err = make('-n', 'TC_LD=1')
    check(r == 0 and b'user/bin/p' not in out and before[:2] == state()[:2] and before[3] == state()[3],
          f'make -n TC_LD=1 when nothing is to do: {out!r} {err}')
    # every program when the way changes, in each direction; and the real make then does just that
    for value, mark in (('check', True), ('1', False), ('check', True)):
        before = state()
        r, out, err = make('-n', 'TC_LD=' + value)
        check(r == 0 and b'user/bin/p1' in out and b'user/bin/p2' in out and before[:2] == state()[:2] and
              before[3] == state()[3], f'make -n TC_LD={value}: {out!r} {err}')
        r, _, err = make('TC_LD=' + value)              # from 1 to check the comparison must run; and back
        check(r == 0 and ('--check' in said()) == mark and 'tcld.py' in said() and
              word() == ('tc-ld-check\n' if mark else 'tc-ld\n'), f'TC_LD={value} after the other: {r} {err} {said()!r}')
        was = linked()
        r, _, err = make('TC_LD=' + value)
        check(r == 0 and linked() == was - 100, f'TC_LD={value} links again every time: {r} {err}')
    # the same changes of way with every file's time the same second: no clock decides who is linked again
    for more, mark in ((('TC_LD=1',), 'tc-ld'), (('TC_LD=check',), 'tc-ld-check'), ((), 'gnu-ld'), (('TC_LD=check',), 'tc-ld-check'),
                       (('TC_LD=1',), 'tc-ld')):
        r, _, err = make_at_once(*more)
        p2 = os.path.join(b, 'user/bin/p2')
        ways = [('tcld.py' in open(p).read(), '--check' in open(p).read()) for p in (p1, p2)]
        check(r == 0 and word() == mark + '\n' and ways == [(mark != 'gnu-ld', mark == 'tc-ld-check')] * 2,
              f'{more} in the same second as the build before: {r} {err} {word()!r} {ways}')
    # a build stopped after the word was written finds the programs it had not reached gone, and links them
    make_at_once('TC_LD=check')
    r, _, err = make_at_once(stamp)                     # (only the file: as if make had been stopped there)
    check(r == 0 and word() == 'gnu-ld\n' and not os.path.exists(p1), f'the word without the programs: {r} {err}')
    r, _, err = make_at_once()
    check(r == 0 and said() == f'gnu-ld {d}/src.o\n', f'the build after one that was stopped: {r} {err}')
    r, _, err = make('TC_LD=1')
    check(r == 0 and 'tcld.py' in said(), f'TC_LD=1 again: {r} {err}')
    # the default build takes the programs back, once; make -n before it says so, and after it says nothing
    before = state()
    r, out, err = make('-n')
    check(r == 0 and b'user/bin/p1' in out and before[:2] == state()[:2] and before[3] == state()[3] and 'tcld.py' in said(),
          f'make -n after TC_LD changed something, or did not say the programs are linked again: {out!r} {err}')
    r, _, err = make()
    check(r == 0 and said() == f'gnu-ld {d}/src.o\n' and word() == 'gnu-ld\n', f'the default build after TC_LD: {r} {err} {said()!r}')
    was = linked()
    r, _, err = make()
    check(r == 0 and linked() == was - 100, 'the default build links again every time')
    r, out, err = make('-n')
    check(r == 0 and b'user/bin/p' not in out, f'make -n says the programs are linked again when they would not be: {out!r}')
    for value in ('0', 'yes', '2'):
        was = said()
        r, _, err = make('TC_LD=' + value)
        check(r != 0 and 'TC_LD=' + value in err and said() == was, f'TC_LD={value} was taken: {r} {err}')
    # a program that joins USER_PROGS below these lines is not linked without its dependencies: the build stops
    late = os.path.join(d, 'late.mk')
    with open(late, 'w') as f:
        f.write(TOY.format(b=os.path.join(d, 'b2'), d=d) + block + 'USER_PROGS += p3\nall: $(BUILD)/user/bin/p3\n')
    r, _, err = run(['make', '-f', late, 'TC_LD=1'], cwd=d)
    check(r != 0 and 'p3' in err and 'TC_LD' in err, f'a program added below the TC_LD lines: {r} {err}')
    r, _, err = run(['make', '-f', late], cwd=d)
    check(r == 0 and open(os.path.join(d, 'b2', 'user/bin/p3')).read() == f'gnu-ld {d}/src.o\n', f'the same without TC_LD: {r} {err}')


def have_gnu():
    for args, words in ((['ld', '-m', 'elf_i386', '--version'], b'GNU ld'), (['ar', '--version'], b'GNU ar'),
                        (['nm', '--version'], b'GNU nm'), (['objcopy', '--version'], b'GNU objcopy'),
                        (['readelf', '--version'], b'GNU readelf'), (['as', '--32', '--version'], b'GNU assembler')):
        try:
            r, text, _ = run(args)
        except OSError:
            return False
        if r or words not in text:
            return False
    return True


def gnu_tools(tools, tmp):
    ld, ar, nm = (os.path.join(tools, t) for t in ('ld', 'ar', 'nm'))
    g = os.path.join(tmp, 'gnu')
    os.mkdir(g)
    env = dict(os.environ, LC_ALL='C')

    def unmerged(name):
        """a copy of a kept object or archive with the merge marks off its string sections, as GNU's ld is given it"""
        copy = os.path.join(g, name.replace('.obj', '.o').replace('.lib', '.a'))
        if not os.path.exists(copy):
            p = subprocess.run(['objcopy', '--set-section-flags', '.rodata*=alloc,readonly,data', fix(name), copy],
                               stderr=subprocess.DEVNULL)
            if p.returncode:                            # (an archive with nothing in it)
                shutil.copy(fix(name), copy)
        return copy

    # GNU's ld now, against ours
    for gnu, opts, inputs, commons in LINKS:
        out = os.path.join(g, gnu)
        libs = [unmerged(i) for i in inputs if i.endswith('.lib')]
        objs = [unmerged(i) for i in inputs if not i.endswith('.lib')]
        line = objs + ['--start-group'] + libs + ['--end-group'] if gnu in GROUPED else [unmerged(i) for i in inputs]
        r, _, err = run(['ld', '-m', 'elf_i386', '-nostdlib', '-T', os.path.join('user', 'user.ld')] + opts + ['-o', out] + line)
        if check(r == 0, f"GNU's ld {gnu}: status {r}: {err}"):
            bad = elfcmp.compare(out, os.path.join(tmp, gnu + '.ours'), commons)
            check(not bad, f"GNU's ld now, {gnu}: " + '; '.join(bad[:4]))

    # GNU's ar and ld read what our ar wrote; ours read what GNU's ar writes now; the bytes are the same
    work = os.path.join(tmp, 'ar')
    ours = os.path.join(work, 'ours.a')
    theirs = os.path.join(work, 'theirs.a')
    members = [n + '.o' for n in A1]
    r1, _, e1 = run([ar, 'rc', ours] + members, cwd=work)
    r2, _, e2 = run(['ar', 'rcsD', theirs] + members, cwd=work)
    check(r1 == 0 and r2 == 0 and read(ours) == read(theirs), f"ar: not the bytes GNU's ar writes: {e1} {e2}")
    r, text, err = run(['ar', 't', ours])
    check(r == 0 and text == ''.join(m + '\n' for m in members).encode(), f"GNU's ar t of ours: {r} {err}")
    r, text, err = run(['nm', '-s', ours])
    index = text.split(b'\n\n')[0]
    r, text2, _ = run(['nm', '-s', theirs])
    check(r == 0 and b'Archive index:' in index and index == text2.split(b'\n\n')[0] and b'lib_c in l_c.o' in index,
          f"GNU's nm -s of ours: {err}")
    r, text, _ = run([ar, 'tv', theirs])
    r2, text2, _ = run(['ar', 'tv', theirs])
    check(r == 0 and text == text2, "ar tv against GNU's")
    r, text, _ = run([ar, 'pv', os.path.join(work, 'mixed.a')])
    r2, text2, _ = run(['ar', 'pv', os.path.join(work, 'mixed.a')])
    check(r == 0 and text == text2, "ar pv against GNU's")
    # a library our ar made, in GNU's ld; and one GNU's ar made with the merge marks off, in ours
    lib1 = os.path.join(g, 'ours1.a')
    r, _, err = run([ar, 'rc', lib1] + [unmerged(n + '.obj') for n in A1])
    out = os.path.join(g, 'with-our-ar')
    objs = [unmerged(i) for i in MULTI[:5]]
    r, _, err = run(['ld', '-m', 'elf_i386', '-nostdlib', '-T', os.path.join('user', 'user.ld'), '--gc-sections', '-o', out] + objs +
                    ['--start-group', lib1, unmerged('liba2.lib'), '--end-group'])
    check(r == 0 and not elfcmp.compare(out, os.path.join(tmp, 'multi-gc.gnu.ours')), f"GNU's ld with our ar's library: {r} {err}")
    out2 = os.path.join(g, 'ours-with-gnu-ar')
    r, _, err = run([ld, '--gc-sections', '-o', out2] + objs + [unmerged('liba1.lib'), unmerged('liba2.lib')])
    check(r == 0 and not elfcmp.compare(out, out2), f"ld with GNU's ar's library: {r} {err}")

    # GNU's nm and readelf on a program ours linked
    for gnu, _, _, _ in LINKS:
        prog = os.path.join(tmp, gnu + '.ours')
        r, text, err = run([nm, prog])
        p = subprocess.run(['nm', prog], stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env)
        if b'no symbols' in p.stderr:
            check(r == 0 and text == b'', f"nm of our {gnu}")
            continue
        check(r == 0 and p.returncode == 0 and sorted(text.split(b'\n')) == sorted(p.stdout.split(b'\n')),
              f"GNU's nm of our {gnu} differs from ours")
        p = subprocess.run(['readelf', '-a', '-W', prog], stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env)
        check(p.returncode == 0 and not p.stderr, f"GNU's readelf of our {gnu}: {p.stderr.decode()[:200]}")
    # a hundred random programs, each linked by both with and without --gc-sections (layouts.py)
    import layouts
    lay = os.path.join(tmp, 'layouts')
    os.mkdir(lay)
    for seed in range(1, 101):
        bad = layouts.compare(ld, seed, lay, os.path.join('user', 'user.ld'))
        check(not bad, 'layouts.py: ' + '; '.join(bad[:3]))

    for name in sorted(os.listdir(FIX)):
        if not name.endswith(('.obj', '.lib')) or name == 'e_x64.obj':
            continue
        for opt in ('', '-n'):
            r, text, err = run([nm] + ([opt] if opt else []) + [fix(name)])
            p = subprocess.run(['nm'] + ([opt] if opt else []) + [fix(name)], stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                               env=env)
            check(r == 0 and text == p.stdout, f"nm {opt} {name} differs from GNU's")


def main(argv):
    if len(argv) != 3 or argv[1] != '--tools':
        print('usage: python3 tests/host/ld/oracle.py --tools DIR', file=sys.stderr)
        return 2
    tools = os.path.abspath(argv[2])
    tmp = tempfile.mkdtemp(prefix='tc-ld-oracle-')
    try:
        kept_files(tools, tmp)
        tcld_switch(tmp)
        gnu = have_gnu()
        if gnu:
            gnu_tools(tools, tmp)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print(f"oracle.py: {checks} checks, {failures} failures"
          + ('' if gnu else " (no GNU binutils for the i386 here: the kept files only, not GNU's tools themselves)"))
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
