#!/usr/bin/env python3
"""The program cc as a program (11/22/26, the C toolchain, track driver): what its main adds to cc_run().

    python3 tests/host/driver/tool.py build/O0/host/tc/cc

Real files: an output written beside its name and renamed, so that a build which fails leaves the program that
was there and nothing beside it, also when the writing itself fails half way; an output that is a device, a pipe
or a folder, which is written where it is or refused and never renamed over; one file under two names (a link);
a program's mode; -E on standard output; the folders SURFCC_INCLUDE and SURFCC_LIB name; __DATE__ and __TIME__
in C's shapes; the three statuses; the usage line against the page's SYNOPSIS. What cc does with its files is
test_driver's, and what the programs it builds do is corpus.py's.

The sysroot is one cc makes here (a crt0.o from assembly that ends the program with main's value through Linux's
int $0x80, a libsurf.a with one function, an empty libcc.a), so this runs on the Mac too; where the host runs i386
Linux programs the program built is also run.
"""
import os
import platform
import re
import resource
import signal
import stat
import subprocess
import sys
import tempfile

checks = failures = 0
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

CRT0 = '\t.text\n\t.globl\t_start\n_start:\n\tcall\tmain\n\tmovl\t%eax,%ebx\n\tmovl\t$1,%eax\n\tint\t$0x80\n\thlt\n'


def check(what, ok, shown=''):
    global checks, failures
    checks += 1
    if not ok:
        failures += 1
        print('FAIL %s\n%s' % (what, shown))


def archive(members):
    """an archive without an index: ld makes its own"""
    data = b'!<arch>\n'
    for name, body in members:
        data += ('%-16s%-12s%-6s%-6s%-8s%-10d`\n' % (name + '/', '0', '0', '0', '644', len(body))).encode()
        data += body + (b'\n' if len(body) & 1 else b'')
    return data


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    cc = os.path.abspath(argv[1])
    runs_i386 = platform.system() == 'Linux' and platform.machine() in ('x86_64', 'i386', 'i486', 'i586', 'i686', 'amd64')
    with tempfile.TemporaryDirectory() as d:
        def small_files():
            """in the child: no file may grow past 64 bytes, and the write that tries fails (EFBIG) rather than
            ending the program"""
            signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
            resource.setrlimit(resource.RLIMIT_FSIZE, (64, 64))

        def run(args, env=None, sysroot=True, limit=False):
            e = dict(os.environ)
            e.pop('SURFCC_INCLUDE', None)
            e.pop('SURFCC_LIB', None)
            if sysroot:
                e.update({'SURFCC_INCLUDE': 'inc', 'SURFCC_LIB': 'lib'})
            e.update(env or {})
            p = subprocess.run([cc] + args, cwd=d, stdin=subprocess.DEVNULL, env=e, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                               preexec_fn=small_files if limit else None)
            return p.returncode, p.stdout.decode('latin-1'), p.stderr.decode('latin-1')

        def put(name, text):
            path = os.path.join(d, name)
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'wb') as f:
                f.write(text if isinstance(text, bytes) else text.encode())

        def get(name):
            with open(os.path.join(d, name), 'rb') as f:
                return f.read()

        def listing():
            return sorted(n for n in os.listdir(d) if os.path.isfile(os.path.join(d, n)))

        put('crt0.s', CRT0)
        put('lib/placeholder', '')
        put('inc/answer.h', '#define ANSWER 42\nint answer(void);\n')
        put('answer.c', '#include <answer.h>\nint answer(void) { return ANSWER; }\nint unused(void) { return 1; }\n')
        put('main.c', '#include <answer.h>\nint main(void) {\n    return answer();\n}\n')
        put('bad.c', 'int main(void) {\n    return nothing;\n}\n')

        r = run(['-c', 'crt0.s', '-o', 'lib/crt0.o'])
        check('an object from assembly, into a folder', r == (0, '', '') and get('lib/crt0.o')[:4] == b'\x7fELF', r)
        r = run(['-c', 'answer.c'])
        check('-c: answer.o beside the command, <answer.h> from SURFCC_INCLUDE', r == (0, '', '') and 'answer.o' in listing(), r)
        check('an object is no program', not os.stat(os.path.join(d, 'answer.o')).st_mode & stat.S_IXUSR)
        put('lib/libsurf.a', archive([('answer.o', get('answer.o'))]))
        put('lib/libcc.a', archive([]))
        os.remove(os.path.join(d, 'answer.o'))

        before = listing()
        r = run(['main.c', '-o', 'prog'])
        check('a program: crt0.o, libsurf.a and libcc.a from SURFCC_LIB', r == (0, '', '') and get('prog')[:4] == b'\x7fELF', r)
        check('nothing but the program is written', listing() == sorted(before + ['prog']), listing())
        check('a program may be run', os.stat(os.path.join(d, 'prog')).st_mode & stat.S_IXUSR)
        good = get('prog')
        if runs_i386:
            p = subprocess.run([os.path.join(d, 'prog')], stdin=subprocess.DEVNULL)
            check('the program runs: main\'s value through the library\'s function', p.returncode == 42, p.returncode)
        r = run(['main.c'])
        check('a.out when -o names nothing', r == (0, '', '') and get('a.out') == good, r)

        r = run(['bad.c', '-o', 'prog'])
        check('an error with its line: status 1', r[0] == 1 and r[1] == '' and r[2].startswith('bad.c:2: error: '), r)
        check('the program that was there is as it was, and nothing is beside it',
              get('prog') == good and not [n for n in listing() if 'tmp' in n], listing())
        put('undef.c', 'int nowhere(void);\nint main(void) { return nowhere(); }\n')
        r = run(['undef.c', '-o', 'prog'])
        check('the linker\'s error: status 1, the program kept',
              r[0] == 1 and "undefined reference to 'nowhere'" in r[2] and get('prog') == good and
              not [n for n in listing() if 'tmp' in n], r)

        put('prog.tmp', 'the user\'s own file\n')
        r = run(['main.c', '-o', 'prog', '-s'])
        check('a file named prog.tmp is the user\'s: left alone', r == (0, '', '') and get('prog.tmp') == b'the user\'s own file\n' and
              len(get('prog')) < len(good) and not [n for n in listing() if n.endswith('.1.tmp')], (r, listing()))

        r = run(['-E', 'main.c'])
        check('-E on standard output', r[0] == 0 and r[2] == '' and '# 1 "main.c"' in r[1] and 'int answer(void);' in r[1], r)
        r = run(['-E', 'main.c', '-o', 'main.i'])
        check('-E -o', r == (0, '', '') and b'int answer(void);' in get('main.i'), r)
        put('when.c', 'const char *d = __DATE__, *t = __TIME__;\n')
        r = run(['-E', 'when.c'])
        check('__DATE__ and __TIME__', r[0] == 0 and
              re.search(r'd = "[A-Z][a-z][a-z] [ 0-9][0-9] [0-9]{4}", \*t = "[0-9][0-9]:[0-9][0-9]:[0-9][0-9]";', r[1]), r)
        r = run(['-S', 'main.c'])
        check('-S: main.s', r == (0, '', '') and b'main:' in get('main.s'), r)

        r = run(['-c', 'main.c'], sysroot=False)
        check('without SURFCC_INCLUDE the headers are SurfOS\'s own folder\'s', r[0] == 1 and 'answer.h' in r[2], r)
        r = run(['main.c', '-I', 'inc'], sysroot=False)
        check('without SURFCC_LIB the libraries are SurfOS\'s own folder\'s: trouble here',
              r[0] == 2 and r[2].startswith('cc: /initrd/lib/crt0.o: ') and 'SURFCC_LIB' in r[2], r)
        r = run(['main.c', '-o', 'nofolder/prog'])
        check('an output that cannot be written: status 2', r[0] == 2 and r[1] == '' and r[2].startswith('cc: nofolder/prog: '), r)
        r = run(['nothere.c'])
        check('a file that is not there: status 2', r[0] == 2 and r[2].startswith('cc: nothere.c: '), r)
        r = run(['-g', '-O2', '-Wall', '-c', 'main.c', '-g'])
        check('-g is said once, -O and -Wall are taken', r == (0, '', 'cc: -g: no debug information is written\n'), r)
        for args, said in ((['-x', 'main.c'], 'cc: unknown option -x\n'), ([], 'cc: no file to build\n'),
                           (['main.c', '-o'], 'cc: -o needs something after it\n')):
            r = run(args)
            check('usage: %s' % ' '.join(args), r[0] == 2 and r[1] == '' and r[2].startswith(said + 'usage: cc [-c] [-S] [-E]'), r)
        r = run(['main.txt'])
        check('a file of no kind cc knows', r[0] == 2 and r[2].startswith('cc: main.txt: cc takes files that end in'), r)

        # 11/30/26 (the review). The usage line and the page say the same words.
        with open(os.path.join(REPO, 'rootfs', 'man', 'cc.txt'), encoding='utf-8') as f:
            page = f.read()
        synopsis = ' '.join(page.split('SYNOPSIS\n', 1)[1].split('\nDESCRIPTION', 1)[0].split())
        r = run([])
        check('the usage line is the page\'s SYNOPSIS', r[2].splitlines()[-1:] == ['usage: ' + synopsis], (r[2], synopsis))

        # A save that fails after its new file was made leaves the old program whole and nothing beside it: the
        # file system refuses every byte past the 64th.
        r = run(['main.c', '-o', 'lim'])
        whole = get('lim') if r[0] == 0 else b''
        before = listing()
        r = run(['main.c', '-o', 'lim', '-s'], limit=True)
        check('a save that fails half way: status 2, said, the old program whole, no new file left',
              r[0] == 2 and r[1] == '' and r[2].startswith('cc: lim: ') and len(whole) > 64 and get('lim') == whole and
              listing() == before, (r, listing()))
        r = run(['-c', 'main.c', '-o', 'fresh.o'], limit=True)
        check('the same for a file that was not there: none is left', r[0] == 2 and listing() == before, (r, listing()))

        # An output that is there and is no regular file is written where it is, or refused: never renamed over.
        before = listing()
        os.mkdir(os.path.join(d, 'dir'))
        r = run(['main.c', '-o', 'dir'])
        check('an output that is a folder: status 2, the folder as it was, nothing beside it',
              r[0] == 2 and r[1] == '' and r[2].startswith('cc: dir: ') and os.path.isdir(os.path.join(d, 'dir')) and
              os.listdir(os.path.join(d, 'dir')) == [] and listing() == before, (r, listing()))
        fifo = os.path.join(d, 'pipe')
        os.mkfifo(fifo)
        reader = os.open(fifo, os.O_RDONLY | os.O_NONBLOCK)
        r = run(['-c', 'main.c', '-o', 'pipe'])
        try:
            got = os.read(reader, 1 << 16)
        except OSError:
            got = b''
        os.close(reader)
        check('an output that is a pipe: the object goes down it, and it is still the pipe',
              r == (0, '', '') and got == get('main.o') and got[:4] == b'\x7fELF' and
              stat.S_ISFIFO(os.stat(fifo).st_mode) and listing() == before, (r, len(got), listing()))
        if os.geteuid() != 0:
            # (not as root: a cc that renamed a file over /dev/null would succeed there, and the test must not be
            # what breaks the machine it runs on; the pipe above is the same code)
            r = run(['-c', 'main.c', '-o', '/dev/null'])
            check('-o /dev/null', r == (0, '', '') and stat.S_ISCHR(os.stat('/dev/null').st_mode) and
                  not os.path.exists('/dev/null.tmp'), r)
        r = run(['-E', 'main.c', '-o', '-'])
        check('-o - is refused: no file named -', r[0] == 2 and r[1] == '' and r[2].startswith('cc: -o -: ') and
              listing() == before, r)

        # One file under two names: a link, which only the system can tell, and the same file by another path.
        put('keep.c', 'int main(void) { return 0; }\n')
        kept = get('keep.c')
        os.symlink('keep.c', os.path.join(d, 'other.c'))
        os.link(os.path.join(d, 'keep.c'), os.path.join(d, 'hard.c'))
        os.symlink('.', os.path.join(d, 'here'))
        for args in (['-c', 'keep.c', '-o', 'other.c'], ['-c', 'keep.c', '-o', 'hard.c'], ['-c', 'other.c', '-o', 'keep.c'],
                     ['-c', 'keep.c', '-o', 'here/keep.c'], ['-c', 'keep.c', '-o', './keep.c'],
                     ['-c', 'keep.c', '-o', os.path.join(d, 'keep.c')], ['-E', 'keep.c', '-o', '../%s/keep.c' % os.path.basename(d)],
                     ['keep.c', '-o', 'inc/../keep.c'], ['-S', './keep.c', '-o', 'KEEP.C'],
                     # (where names keep their case no KEEP.C is there for the system to compare: only the names
                     # say so, made whole against the working folder, by FAT's rule on every host)
                     ['-c', 'keep.c', '-o', os.path.join(d, 'KEEP.C')]):
            r = run(args)
            check('an output that is an input by another name: %s' % ' '.join(a.replace(d, 'HERE').replace(os.path.basename(d), 'HERE') for a in args),
                  r[0] == 2 and r[1] == '' and 'it would be written over' in r[2] and get('keep.c') == kept and
                  os.path.islink(os.path.join(d, 'other.c')), r)

    print('cc tool: %d checks, %d failures%s' % (checks, failures, '' if runs_i386 else ' (the program built was not run: no i386 Linux here)'))
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
