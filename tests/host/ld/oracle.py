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
    - the statuses: 0, 1 for what is in the files, 2 for a file that is not there or a mistake in the command.

  where GNU's binutils for the i386 are installed (the build's Docker image; not the Mac), against the tools
  themselves, both ways:
    - GNU's ld links the kept objects now, and that program is the one SurfOS's ld links;
    - GNU's ar lists and GNU's ld links from an archive SurfOS's ar wrote; SurfOS's ar and ld read one GNU's ar
      writes now, and the two archives are the same bytes;
    - GNU's nm and readelf read a program SurfOS's ld linked: the same symbols, and no complaint.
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
]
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
                        (['-r', objs[0]], '-r'), (['--frobnicate', objs[0]], 'unknown option'), ([], 'usage'),
                        (['-m', 'elf_x86_64', objs[0]], 'only elf_i386'), (['-Ttext', 'soon', objs[0]], 'no address'),
                        (['-o'], 'needs a value')):
        r, _, err = run([ld] + args)
        check(r == 2 and words in err, f'ld {args}: status {r}: {err}')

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
    for args in (['t'], ['q', 'a1.a'], ['rd', 'a1.a'], []):
        r, _, err = run([ar] + args, cwd=work)
        check(r == 2 and 'usage' in err, f'ar {args}: status {r}: {err}')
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
    for name in ('m_main.obj', 'm_asm.obj', 'c_body.obj', 'liba1.lib', 'multi-gc.gnu'):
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


def have_gnu():
    for args, words in ((['ld', '-m', 'elf_i386', '--version'], b'GNU ld'), (['ar', '--version'], b'GNU ar'),
                        (['nm', '--version'], b'GNU nm'), (['objcopy', '--version'], b'GNU objcopy'),
                        (['readelf', '--version'], b'GNU readelf')):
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
            subprocess.run(['objcopy', '--set-section-flags', '.rodata*=alloc,readonly,data', fix(name), copy], check=True,
                           stderr=subprocess.DEVNULL)
        return copy

    # GNU's ld now, against ours
    for gnu, opts, inputs, commons in LINKS:
        out = os.path.join(g, gnu)
        libs = [unmerged(i) for i in inputs if i.endswith('.lib')]
        objs = [unmerged(i) for i in inputs if not i.endswith('.lib')]
        r, _, err = run(['ld', '-m', 'elf_i386', '-nostdlib', '-T', os.path.join('user', 'user.ld')] + opts + ['-o', out] + objs +
                        (['--start-group'] + libs + ['--end-group'] if libs else []))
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
