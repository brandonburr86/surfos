#!/usr/bin/env python3
"""make (user/make/), built for the host, against GNU make, process against process, on the corpus in tests/host/make/:
the same makefiles, the same files with the same times, the same command line; then the same standard output (the commands
in their order, what they print, make's own lines), the same status and the same files afterwards. 11/22/26, the C
toolchain, track make.

    tests/test_make.py build/O0/host/tc/make [-v] [--oracle make] [--generated N] [--shaped N] [--first SEED]
                       [--show N] [--list] [name...]

The oracle is the make on PATH when it is GNU's: 4.3 in the devenv (make unittest), 3.81 on the Mac. With none it says so
and passes. A case whose first lines say "@needs 4" is skipped under an older one.

A case (NAME.mkt) is text. Lines until the first @ are its description.

    @file NAME      the lines up to the next @ line are the file's content (@@ at the start of one is a @)
    @touch NAME...  empty files
    @dir NAME...    folders
    @env NAME=VALUE for the runs that follow (NAME alone takes it away)
    @run ARGS...    run both makes so and compare; the files stay as the run left them
    @fresh          the files as they were at the start again
    @rm NAME...     after a run: these are removed (and @file, @touch, @dir after a run write anew, newest of all)
    @gone NAME...   before a run: files in the middle of a chain of rules, which GNU make deletes when the run ends,
                    saying "rm NAME..."; SurfOS's make deletes none, so the line is taken out of GNU's output and
                    the files out of SurfOS's folder before the two are compared

Times. SurfOS's make calls a target out of date when it is NOT NEWER than a prerequisite, GNU's when it is older, and
SurfOS's make waits for the clock so that what it builds is newer. Neither must show here, so the test drives the times:
the files of a case start 10 seconds apart in the order the case names them, a day ago; after every run the files the run
wrote are set 10 seconds apart again, in the order the oracle's run wrote them, later than everything before, in both
folders alike; and SurfOS's make runs with --no-wait. No two files ever have one time, so the two rules agree. The rule
itself, the wait and the clock are tests/host/test_make.c's, on a clock of its own.

Not compared: standard error (the wording is each make's own; SurfOS's must say something whenever its status is not 0),
and -p. After the corpus come a few checks of the program alone, which no other make can be asked: $(MAKE) when make was
started by a relative path or from a folder with a blank in its name, and MAKEFLAGS as another make, or a hand, would
have left it. And last, makefiles of pattern rules made from numbers (--generated, 250 unless said), each run without
its commands and with them: the rule search is GNU make's, also where its manual says otherwise (user/make/mkrule.c),
so the two must make the same targets, each by the same rule from the same prerequisites, and end with the same status.

And makefiles of every shape (--shaped, 100 unless said; the fourth review): several rules for a pattern, prefixes, rules
for any name, prerequisites without %, order-only ones, rules without prerequisites or without a recipe, suffix rules,
explicit and static pattern rules, phony targets, .SECONDARY, .INTERMEDIATE, .PRECIOUS, .DEFAULT, names in a folder;
recipes that write their target, do not, or fail. Each is run plain, -n, -q, -k, -B, -B -n, -k -n and -k -B from the
files as given, and plain, -n and -q again after a first run and some files touched or removed. Compared: the status,
the recipes run and their order, the files afterwards. A difference is shown at its smallest (--show, 5 unless said)."""

import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
CORPUS = os.path.join(HERE, 'host', 'make')
TIMEOUT = 60

args = sys.argv[1:]
VERBOSE = '-v' in args
LIST = '--list' in args
ORACLE = 'make'
if '--oracle' in args:
    ORACLE = args[args.index('--oracle') + 1]
    del args[args.index('--oracle'):args.index('--oracle') + 2]
GENERATED, FIRST = 250, 1                       # generated makefiles, from this number on
SHAPED, SHOW = 100, 5                           # makefiles of every shape; how many differences are shown at their smallest
if '--shaped' in args:
    SHAPED = int(args[args.index('--shaped') + 1])
    del args[args.index('--shaped'):args.index('--shaped') + 2]
if '--show' in args:
    SHOW = int(args[args.index('--show') + 1])
    del args[args.index('--show'):args.index('--show') + 2]
if '--generated' in args:
    GENERATED = int(args[args.index('--generated') + 1])
    del args[args.index('--generated'):args.index('--generated') + 2]
if '--first' in args:
    FIRST = int(args[args.index('--first') + 1])
    del args[args.index('--first'):args.index('--first') + 2]
args = [a for a in args if a not in ('-v', '--list')]
if not args:
    sys.exit(__doc__)
OURS = os.path.abspath(args[0])
ONLY = set(args[1:])

checks = failures = skipped = 0
OWN = 27                                        # own_checks()'s
BIN = OURS


def oracle_version():
    path = shutil.which(ORACLE)
    if not path:
        return None, None
    try:
        out = subprocess.run([path, '--version'], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=TIMEOUT).stdout
    except (OSError, subprocess.TimeoutExpired):
        return None, None
    m = re.match(rb'GNU Make (\d+)\.(\d+)', out)
    return (path, (int(m.group(1)), int(m.group(2)))) if m else (None, None)


ORACLE_PATH, VERSION = oracle_version()


def parse(path):
    """the case's steps: ('file', name, text), ('dir', name), ('env', name, value), ('run', args), ('fresh',), and what it needs"""
    steps, needs = [], 0
    name, lines = None, []

    def close():
        nonlocal name, lines
        if name is not None:
            steps.append(('file', name, ''.join(lines)))
        name, lines = None, []

    with open(path, encoding='utf-8', newline='') as f:
        seen = False
        for line in f:
            if line.startswith('@@'):           # a line of a file that begins with @
                line = line[1:]
            elif line.startswith('@'):
                line = '\0' + line
            if not line.startswith('\0'):
                if name is not None:
                    lines.append(line)
                elif seen and line.strip():
                    raise ValueError(f'{path}: text outside a @file: {line!r}')
                continue
            seen = True
            close()
            word, _, rest = line[1:].rstrip('\n').partition(' ')
            if word == '@file':
                name = rest.strip()
            elif word == '@touch':
                steps.extend(('file', n, '') for n in rest.split())
            elif word == '@dir':
                steps.extend(('dir', n) for n in rest.split())
            elif word == '@env':
                n, eq, v = rest.strip().partition('=')
                steps.append(('env', n, v if eq else None))
            elif word == '@run':
                steps.append(('run', shlex.split(rest)))
            elif word == '@rm':
                steps.extend(('rm', n) for n in rest.split())
            elif word == '@fresh':
                steps.append(('fresh',))
            elif word == '@gone':
                steps.append(('gone', rest.split()))
            elif word == '@needs':
                needs = int(rest)
            else:
                raise ValueError(f'{path}: {word}?')
        close()
    return steps, needs


def tree(root):
    """every file and folder under root: name -> its bytes (None for a folder)"""
    found = {}
    for base, dirs, files in os.walk(root):
        dirs.sort()
        for n in dirs:
            found[os.path.relpath(os.path.join(base, n), root)] = None
        for n in files:
            p = os.path.join(base, n)
            with open(p, 'rb') as f:
                found[os.path.relpath(p, root)] = f.read()
    return found


def times(root):
    return {n: os.stat(os.path.join(root, n)).st_mtime_ns for n in tree(root)}


class Folder:
    """one make's copy of a case's files"""

    def __init__(self, prog, extra):
        self.root = os.path.realpath(tempfile.mkdtemp(prefix='mktest'))
        self.prog, self.extra = prog, extra
        self.clock = int(time.time()) - 86400
        self.before = {}

    def populate(self, steps):
        shutil.rmtree(self.root)
        os.mkdir(self.root)
        self.clock = int(time.time()) - 86400
        for s in steps:
            p = os.path.join(self.root, s[1]) if s[0] in ('file', 'dir') else None
            if s[0] == 'dir':
                os.makedirs(p, exist_ok=True)
            elif s[0] == 'file':
                os.makedirs(os.path.dirname(p), exist_ok=True)
                with open(p, 'w', encoding='utf-8') as f:
                    f.write(s[2])
            if p:
                self.stamp(s[1])
        self.before = times(self.root)

    def change(self, s):
        """a file written or removed between two runs: newer than everything there"""
        p = os.path.join(self.root, s[1])
        if s[0] == 'rm':
            if os.path.isdir(p):
                shutil.rmtree(p)
            elif os.path.lexists(p):
                os.remove(p)
        elif s[0] == 'dir':
            os.makedirs(p, exist_ok=True)
        else:
            os.makedirs(os.path.dirname(p), exist_ok=True)
            with open(p, 'w', encoding='utf-8') as f:
                f.write(s[2])
        if s[0] != 'rm':
            self.stamp(s[1])
        self.before = times(self.root)

    def stamp(self, name):
        self.clock += 10
        os.utime(os.path.join(self.root, name), (self.clock, self.clock))

    def run(self, argv, env):
        e = {'PATH': os.environ.get('PATH', '/usr/bin:/bin'), 'LC_ALL': 'C', 'HOME': os.path.dirname(BIN)}
        e.update(env)
        try:
            p = subprocess.run([self.prog] + self.extra + argv, cwd=self.root, env=e, stdin=subprocess.DEVNULL,
                               stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=TIMEOUT)
        except subprocess.TimeoutExpired:
            return b'(it did not end)', b'', -1
        out = p.stdout.replace(self.root.encode(), b'<DIR>')
        return re.sub(rb'[^\s\'"]*/make(?=\s|$)', b'make', out, flags=re.M), p.stderr, p.returncode

    def written(self):
        """the names the last run wrote, oldest first"""
        now = times(self.root)
        changed = [n for n in now if self.before.get(n) != now[n]]
        return sorted(changed, key=lambda n: (now[n], n))

    def settle(self, order):
        """the files a run wrote, 10 seconds apart in this order, after everything else"""
        self.clock += 1000
        for n in order:
            if os.path.lexists(os.path.join(self.root, n)):
                self.stamp(n)
        self.before = times(self.root)

    def remove(self):
        shutil.rmtree(self.root, ignore_errors=True)


def gnu_text(out):
    """GNU 3.81 writes `x' where 4 writes 'x'"""
    return re.sub(rb"`([^'`\n]*)'", rb"'\1'", out)


def show(what, a, b):
    print(f'      {what}:')
    for label, text in (('GNU', a), ('SurfOS', b)):
        for line in (text.decode('utf-8', 'replace').splitlines() or ['(nothing)']):
            print(f'        {label:6} | {line}')


def run_case(path):
    global checks, failures, skipped
    name = os.path.basename(path)[:-4]
    steps, needs = parse(path)
    if needs and VERSION[0] < needs:
        skipped += 1
        if VERBOSE:
            print(f'skip {name}: needs GNU make {needs}')
        return
    gnu, ours = Folder(ORACLE_PATH, []), Folder(BIN, ['--no-wait'])
    initial, started = [], False
    env = {}
    gone = []
    try:
        for s in steps:
            if s[0] in ('file', 'dir') and not started:
                initial.append(s)
            elif s[0] in ('file', 'dir', 'rm'):
                gnu.change(s)
                ours.change(s)
            elif s[0] == 'fresh' or (s[0] == 'run' and not started):
                gnu.populate(initial)
                ours.populate(initial)
                started = True
            elif s[0] == 'env':
                if s[2] is None:
                    env.pop(s[1], None)
                else:
                    env[s[1]] = s[2]
            if s[0] == 'gone':
                gone = s[1]
            if s[0] != 'run':
                continue
            checks += 1
            a_out, a_err, a_rc = gnu.run(s[1], env)
            b_out, b_err, b_rc = ours.run(s[1], env)
            a_out = gnu_text(a_out)
            if gone:
                names = set(n.encode() for n in gone)
                a_out = b'\n'.join(line for line in a_out.split(b'\n')
                                   if not (line.startswith(b'rm ') and set(line.split()[1:]) <= names))
                for n in gone:
                    if os.path.lexists(os.path.join(ours.root, n)):
                        os.remove(os.path.join(ours.root, n))
                gone = []
            a_tree, b_tree = tree(gnu.root), tree(ours.root)
            bad = []
            if a_out != b_out:
                bad.append('standard output')
            if a_rc != b_rc:
                bad.append(f'status (GNU {a_rc}, SurfOS {b_rc})')
            if a_tree != b_tree:
                bad.append('the files afterwards')
            if b_rc > 1 and not b_err.strip():
                bad.append('status %d and nothing said' % b_rc)
            if b'Sanitizer' in b_err or b'runtime error' in b_err:
                bad.append('a sanitizer spoke')
            if bad:
                failures += 1
                print(f'FAIL {name}: make {" ".join(s[1])}: ' + ', '.join(bad))
                show('standard output', a_out, b_out)
                show('standard error', a_err, b_err)
                if a_tree != b_tree:
                    for n in sorted(set(a_tree) | set(b_tree)):
                        if a_tree.get(n, 0) != b_tree.get(n, 0):
                            print(f'      file {n}: GNU {a_tree.get(n, "(none)")!r}, SurfOS {b_tree.get(n, "(none)")!r}')
            elif VERBOSE:
                print(f'ok   {name}: make {" ".join(s[1])}')
            order = gnu.written()
            gnu.settle(order)
            ours.settle(order + [n for n in ours.written() if n not in order])
    finally:
        gnu.remove()
        ours.remove()


def own(what, ok, detail=b''):
    global checks, failures
    checks += 1
    if not ok:
        failures += 1
        print(f'FAIL {what}')
        for line in detail.decode('utf-8', 'replace').splitlines():
            print('        ' + line)


def own_checks():
    """what GNU make cannot be asked, of the program itself (the review of 11/22/26)"""
    root = os.path.realpath(tempfile.mkdtemp(prefix='mkown'))
    env = {'PATH': os.environ.get('PATH', '/usr/bin:/bin'), 'LC_ALL': 'C', 'HOME': root}

    def put(name, text):
        os.makedirs(os.path.dirname(os.path.join(root, name)), exist_ok=True)
        with open(os.path.join(root, name), 'w', encoding='utf-8') as f:
            f.write(text)

    def gone(name):
        if os.path.exists(os.path.join(root, name)):
            os.remove(os.path.join(root, name))

    def run(argv, cwd='.', **more):
        p = subprocess.run(argv, cwd=os.path.join(root, cwd), env=dict(env, **more), stdin=subprocess.DEVNULL,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=TIMEOUT)
        return p.returncode, p.stdout

    try:
        # $(MAKE) when make was started by a path that is not whole: it must still name make after -C and after a cd
        os.mkdir(os.path.join(root, 'bin'))
        os.symlink(OURS, os.path.join(root, 'bin', 'make'))
        put('Makefile', 'all:\n\t@$(MAKE) -C sub\n\t@cd sub && $(MAKE) again\n')
        put('sub/Makefile', 'all: ; @echo in sub\nagain: ; @echo again in sub\n')
        put('deep/er/Makefile', 'all: ; @$(MAKE) -C ../../sub\n')
        for argv, cwd in ((['bin/make'], '.'), (['./bin/make'], '.'), (['bin/make', '-C', 'deep/er'], '.'),
                          (['../bin/make', '-C', '../deep/er'], 'sub')):
            rc, out = run(argv + ['--no-wait', '--no-print-directory'], cwd)
            own(f'$(MAKE) from {" ".join(argv)}', rc == 0 and b'in sub' in out, out)
        # MAKEFLAGS of another make: an option's argument is not this make's letters
        put('flags/Makefile', 'all:\n\t@echo built > out.txt\n')
        for flags in (' -Oline', ' -Iinclude', 'k -j8 -Otarget --jobserver-auth=3,4', ' -I inc -o old.o -W new.c'):
            gone('flags/out.txt')
            rc, out = run([OURS, '--no-wait'], 'flags', MAKEFLAGS=flags)
            own(f'MAKEFLAGS={flags!r} builds', rc == 0 and os.path.exists(os.path.join(root, 'flags/out.txt')), out)
        for flags in ('t', '--touch', 'kt'):
            rc, out = run([OURS], 'flags', MAKEFLAGS=flags)
            own(f'MAKEFLAGS={flags} is refused', rc == 2 and b'-t' in out, out)
        # (the second review) a bare first word that is not all this make's letters is nobody's dry run; -L has no argument
        gone('flags/out.txt')
        rc, out = run([OURS, '--no-wait'], 'flags', MAKEFLAGS='Oline')
        own('MAKEFLAGS=Oline builds', rc == 0 and os.path.exists(os.path.join(root, 'flags/out.txt')), out)
        gone('flags/out.txt')
        rc, out = run([OURS, '--no-wait'], 'flags', MAKEFLAGS='-L -n')
        own('MAKEFLAGS="-L -n" is a dry run', rc == 0 and not os.path.exists(os.path.join(root, 'flags/out.txt')), out)
        # (the third review) GNU make's own first word, which holds letters this make has no option for: 3.81 writes
        # Rrn for -nR, nd for -nd, pn for -np. Each is a dry run here; and GNU make -nR over a line that runs this
        # make (+) must not build anything through it
        for flags in ('Rrn', 'nd', 'pn', 'nL', 'nwB', 'ikn'):
            gone('flags/out.txt')
            rc, out = run([OURS, '--no-wait'], 'flags', MAKEFLAGS=flags)
            own(f'MAKEFLAGS={flags} is a dry run', rc == 0 and not os.path.exists(os.path.join(root, 'flags/out.txt')), out)
        gone('flags/out.txt')
        rc, out = run([OURS, '--no-wait'], 'flags', MAKEFLAGS='Rr')
        own('MAKEFLAGS=Rr builds', rc == 0 and os.path.exists(os.path.join(root, 'flags/out.txt')), out)
        put('outer/Makefile', f'all:\n\t+@{BIN} --no-wait -f sub.mk\n')
        put('outer/sub.mk', 'all:\n\t@echo built > out.txt\n')
        for args, built in ((['-nR'], False), (['-n', '-d'], False), (['-R'], True)):
            gone('outer/out.txt')
            rc, out = run([ORACLE_PATH] + args, 'outer')
            own(f'GNU make {" ".join(args)} over this make: {"built" if built else "a dry run"}',
                rc == 0 and os.path.exists(os.path.join(root, 'outer/out.txt')) == built, out[-2000:])
        # (the fourth review) a macro whose name begins with -, as a GNU make above writes it: bare, after its --
        put('dash/Makefile', 'all:\n\t@echo "built [$(-n)]" > out.txt\n')
        rc, out = run([OURS, '--no-wait'], 'dash', MAKEFLAGS=' -- -n=1')
        own('MAKEFLAGS=" -- -n=1" is a macro, not a dry run', rc == 0 and os.path.exists(os.path.join(root, 'dash/out.txt')) and
            open(os.path.join(root, 'dash/out.txt')).read() == 'built [1]\n', out)
        gone('dash/out.txt')
        put('dash/outer.mk', f'all:\n\t+@{BIN} --no-wait\n')
        if VERSION[0] >= 4:
            rc, out = run([ORACLE_PATH, '-f', 'outer.mk', '--', '-n=1'], 'dash')
            own('GNU make -- -n=1 over this make: the macro arrives', rc == 0 and os.path.exists(os.path.join(root, 'dash/out.txt')) and
                open(os.path.join(root, 'dash/out.txt')).read() == 'built [1]\n', out[-2000:])
        else:                                   # 3.81 hands it down as MAKEFLAGS=-n=1, which is -n to itself too
            own('(GNU make 3.81 writes such a macro as an option)', True)
        # $(MAKE) when the folder make was started in has a blank and a quote in its name: one word for the shell
        odd = "sp ace'q $x"
        os.makedirs(os.path.join(root, odd, 'bin'))
        os.symlink(OURS, os.path.join(root, odd, 'bin', 'make'))
        put(odd + '/Makefile', 'all:\n\t@$(MAKE) -C sub\n\t@cd sub && $(MAKE) again\n')
        put(odd + '/sub/Makefile', 'all: ; @echo in sub\nagain: ; @echo again in sub\n')
        for argv in (['bin/make'], [os.path.join(root, odd, 'bin', 'make')]):
            rc, out = run(argv + ['--no-wait', '--no-print-directory'], odd)
            own(f'$(MAKE) from a folder with a blank in its name ({argv[0][:8]})', rc == 0 and out == b'in sub\nagain in sub\n', out)
    finally:
        shutil.rmtree(root, ignore_errors=True)


def generated(seed):
    """a makefile of pattern rules from a number, the files that are there, the goals: chains, circles between rules,
    several rules for one pattern, rules for any name, a suffix inside a suffix, prefixes (under GNU make 4, which
    like SurfOS's make tries the rule whose % matches least first; 3.81 goes by the makefile's order alone)"""
    state = [(seed * 2654435761 + 12345) & 0xffffffff or 1]

    def gen(n):
        x = state[0]
        x ^= (x << 13) & 0xffffffff
        x ^= x >> 17
        x ^= (x << 5) & 0xffffffff
        state[0] = x
        return x % n

    stems = ('x', 'y', 'px')
    suf = 'abcdef'[:3 + gen(4)]
    pick = lambda: suf[gen(len(suf))]
    goals = [f'{stems[gen(3)]}.{pick()}' for _ in range(1 + gen(3))]
    lines = ['all: ' + ' '.join(goals)]
    for i in range(2 + gen(9)):
        a, c, k = pick(), pick(), gen(20)
        if k < 12:
            head = f'%.{a}: %.{c}'
        elif k < 14:
            head = f'%.{a}: %.{c} %.{pick()}'
        elif k == 14:
            head = f'%.{a}: %.{c} common'
        elif k == 15 and VERSION[0] >= 4:
            head = f'p%.{a}: %.{c}'
        elif k == 16 and VERSION[0] >= 4:
            head = f'p%.{a}:'
        elif k == 17:
            head = f'%: %.{c}'
        elif k == 18:
            head = f'%.{a}: %.{a}.{c}'
        else:
            head = f'%.{a}: %'
        lines += [head, f'\t@echo r{i} $@ from $^; touch $@']
    if not gen(6):
        lines.append(f'x.{pick()}: y.{pick()}')
    if not gen(8):
        lines += [f'y.{pick()}:', '\t@echo explicit $@; touch $@']
    files = []
    for stem in stems:
        for c in suf:
            if not gen(4):
                files.append(f'{stem}.{c}')
                if not gen(5):
                    files.append(f'{stem}.{c}.{pick()}')
    if gen(2):
        files.append('x')
    if gen(2):
        files.append('common')
    return '\n'.join(lines) + '\n', files, goals if gen(2) else goals[::-1]


def generated_checks(count, first=1):
    """Generated makefiles through both makes, without the commands (-n) and with them (files appear as the run goes):
    the same status and the same targets made, each by the same rule from the same prerequisites."""
    global checks, failures

    def run(prog, extra, text, files, args):
        d = tempfile.mkdtemp(prefix='mkgen')
        try:
            with open(os.path.join(d, 'Makefile'), 'w', encoding='utf-8') as f:
                f.write(text)
            t = time.time() - 86400
            for i, name in enumerate(files + ['Makefile']):
                if name != 'Makefile':
                    open(os.path.join(d, name), 'w').close()
                os.utime(os.path.join(d, name), (t + 10 * i, t + 10 * i))
            p = subprocess.run([prog] + extra + args, cwd=d, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                               stderr=subprocess.PIPE, env={'PATH': os.environ.get('PATH', '/usr/bin:/bin'), 'LC_ALL': 'C'},
                               timeout=TIMEOUT)
            return p.returncode, p.stdout.decode('utf-8', 'replace'), p.stderr.decode('utf-8', 'replace')
        except subprocess.TimeoutExpired:
            return -1, '(it did not end)', ''
        finally:
            shutil.rmtree(d, ignore_errors=True)

    def chosen(out):
        made = {}
        for line in out.splitlines():
            m = re.match(r'(?:echo )?(r\d+|explicit) (\S+)(?: from ([^;]*))?', line)
            if m:
                made[m.group(2)] = (m.group(1), (m.group(3) or '').strip())
        return made

    for seed in range(first, first + count):
        text, files, goals = generated(seed)
        for real in (False, True):
            args = ['-r'] + ([] if real else ['-n']) + goals
            g = run(ORACLE_PATH, [], text, files, args)
            o = run(BIN, ['--no-wait'], text, files, args)
            checks += 1
            if g[0] < 0:
                continue                                # the oracle gave no answer: nothing to compare with
            a, b = chosen(g[1]), chosen(o[1])
            bad = [f'{t}: GNU {a[t]}, SurfOS {b.get(t, "does not make it")}' for t in a if a[t] != b.get(t)]
            bad += [f'{t}: SurfOS {b[t]}, GNU does not make it' for t in b if t not in a]
            if g[0] != o[0]:
                bad.append(f'status: GNU {g[0]}, SurfOS {o[0]}')
            if 'Sanitizer' in o[2] or 'runtime error' in o[2]:
                bad.append('a sanitizer spoke')
            if bad:
                failures += 1
                print(f'FAIL generated makefile {seed}: make {" ".join(args)}: ' + '; '.join(bad))
                print('      files: ' + ' '.join(files))
                for label, body in (('Makefile', text), ('GNU', g[1] + g[2]), ('SurfOS', o[1] + o[2])):
                    for line in body.splitlines():
                        print(f'        {label:8} | {line}')


# --- makefiles of every shape, run every way (the fourth review) ---------------------------------------------------

FIRST_RUNS = ([], ['-n'], ['-q'], ['-k'], ['-B'], ['-B', '-n'], ['-k', '-n'], ['-k', '-B'])
SECOND_RUNS = ([], ['-n'], ['-q'])
EXCUSED = {}                                    # class of difference that is let pass -> how many runs; none is silent


def shaped(seed):
    """A makefile of many shapes from a number, as a case: 'blocks' (each a rule with its recipe, or a line), 'files'
    (oldest first, 10 seconds apart), 'goals', and for the second run 'touch' and 'rm'. Recipes say which rule they
    are and what they were given, and then write their target, do not write it, or fail (touch into a folder that
    is not there). Only echo and touch, only inside the case's own folder."""
    state = [(seed * 2246822519 + 374761393) & 0xffffffff or 1]

    def gen(n):
        x = state[0]
        x ^= (x << 13) & 0xffffffff
        x ^= x >> 17
        x ^= (x << 5) & 0xffffffff
        state[0] = x
        return x % n

    four = VERSION[0] >= 4                      # prefix and folder patterns go by the stem's length: GNU make 4's order
    stems = ('x', 'y', 'px')
    suf = 'abcdef'[:3 + gen(4)]
    folder = four and not gen(4)
    pick = lambda: suf[gen(len(suf))]
    count = [0]

    def name():
        n = f'{stems[gen(3)]}.{pick()}'
        return 'd/' + n if folder and not gen(3) else n

    def recipe(always=False):
        count[0] += 1
        k = gen(20)
        lines = [f'\t@echo "r{count[0]}: $@ from $^"']
        if k < 14 or always:
            lines.append('\t@touch $@')
        elif k < 17:
            lines.append('\t@touch nodir/$@ 2>/dev/null')
        return '\n'.join(lines) + '\n'

    blocks = []
    phony = not gen(4)
    for _ in range(2 + gen(8)):
        a, c, k = pick(), pick(), gen(30)
        if k < 10:
            head = f'%.{a}: %.{c}'
        elif k < 12:
            head = f'%.{a}: %.{c} %.{pick()}'
        elif k == 12:
            head = f'%.{a}: %.{c} common'
        elif k == 13:
            head = f'%.{a}: %.{c} | %.{pick()}'
        elif k == 14:
            head = f'%.{a}:'
        elif k == 15:
            blocks.append(f'%.{a}: %.{c}\n')    # prerequisites and no recipe
            continue
        elif k == 16 and four:
            head = f'p%.{a}: %.{c}'
        elif k == 17 and four:
            head = f'p%.{a}:'
        elif k == 18:
            head = f'%: %.{c}'
        elif k == 19:
            head = f'%.{a}: %.{a}.{c}'
        elif k == 20:
            head = f'%.{a}: %'
        elif k == 21 and folder:
            head = f'd/%.{a}: d/%.{c}'
        elif k == 22 and folder:
            head = f'd/%: d/x.{c}'
        elif k == 23 and phony:
            head = f'%.{a}: p1'
        elif k == 24:
            head = f'%.{a}: {name()}'
        elif k == 25:
            head = f'%.{a}: %.{c} | common'
        else:
            head = f'%.{a}: %.{c}'
        blocks.append(head + '\n' + recipe())
    if not gen(4):                              # the old suffix rules
        a = pick()
        c = suf[(suf.index(a) + 1 + gen(len(suf) - 1)) % len(suf)]      # two suffixes: ".a.a:" is no suffix rule
        blocks.append(f'.SUFFIXES: .{a} .{c}\n')
        blocks.append(f'.{a}.{c}:\n' + recipe())
        if not gen(3):
            blocks.append(f'.{c}:\n' + recipe())
    for _ in range(gen(4)):                     # explicit rules, with a recipe and without
        k = gen(6)
        t = name()
        if k == 0:
            blocks.append(f'{t}: {name()}\n')
        elif k == 1:
            blocks.append(f'{t}:\n' + recipe())
        elif k == 2:
            blocks.append(f'{t}: {name()} common\n' + recipe())
        elif k == 3:
            blocks.append(f'{t}: {name()} | {name()}\n' + recipe())
        elif k == 4 and phony:
            blocks.append(f'{t}: p1 {name()}\n' + recipe())
        else:
            blocks.append(f'{t}: {name()}\n' + recipe())
    if not gen(5):                              # a static pattern rule
        a = pick()
        blocks.append(f'x.{a} y.{a}: %.{a}: %.{pick()}\n' + recipe())
    if phony:
        blocks.append('.PHONY: p1\n')
        blocks.append('p1:\n' + (f'\t@echo "p1: $@"\n' if gen(2) else ''))
    k = gen(16)
    if k == 0 or k == 1:
        blocks.append('.SECONDARY:\n')
    elif k == 2 or k == 3:
        blocks.append(f'.SECONDARY: {name()}\n')
    elif k == 4 or k == 5:
        blocks.append(f'.INTERMEDIATE: {name()}\n')
    elif k == 6:
        blocks.append(f'.PRECIOUS: {name()}\n')
    elif k == 7:
        blocks.append(f'.PRECIOUS: %.{pick()}\n')
    if not gen(10):
        blocks.append('.DEFAULT:\n\t@echo "default: $@"\n' + ('\t@touch $@\n' if gen(2) else ''))
    goals = [name() for _ in range(1 + gen(3))]
    blocks.insert(0, 'all: ' + ' '.join(goals) + '\n')
    files = []
    for stem in stems:
        for c in suf:
            if not gen(4):
                files.append(f'{stem}.{c}')
                if not gen(5):
                    files.append(f'{stem}.{c}.{pick()}')
            if folder and not gen(5):
                files.append(f'd/{stem}.{c}')
    if gen(2):
        files.append('x')
    if gen(2):
        files.append('common')
    for i in range(len(files) - 1, 0, -1):      # their ages in any order
        j = gen(i + 1)
        files[i], files[j] = files[j], files[i]
    made = sorted(set(goals) | set(files) | {f'{stem}.{c}' for stem in stems for c in suf})
    touch = [made[gen(len(made))] for _ in range(gen(3))]
    rm = [made[gen(len(made))] for _ in range(gen(3))]
    k = gen(4)
    goals = [] if k == 0 else goals if k == 1 else goals[::-1] if k == 2 else goals[:1]
    return {'blocks': blocks, 'files': files, 'goals': goals, 'touch': touch, 'rm': rm}


class Shaped:
    """one case in two folders, GNU make's and SurfOS's: the files as the case gives them, a run, what it did"""
    T0 = int(time.time()) - 86400

    def __init__(self):
        self.dirs = [tempfile.mkdtemp(prefix='mkshg'), tempfile.mkdtemp(prefix='mkshs')]
        self.progs = [[ORACLE_PATH], [BIN, '--no-wait']]

    def remove(self):
        for d in self.dirs:
            shutil.rmtree(d, ignore_errors=True)

    def reset(self, case):
        for d in self.dirs:
            for n in os.listdir(d):
                p = os.path.join(d, n)
                shutil.rmtree(p) if os.path.isdir(p) else os.remove(p)
            os.mkdir(os.path.join(d, 'd'))
            # "mk: ;": GNU make would otherwise look for a way to make the makefile again, which SurfOS's make never does
            with open(os.path.join(d, 'mk'), 'w', encoding='utf-8') as f:
                f.write(''.join(case['blocks']) + 'mk: ;\n')
            os.utime(os.path.join(d, 'mk'), (self.T0 - 1000, self.T0 - 1000))
            for i, n in enumerate(case['files']):
                self.stamp(d, n, i)

    def stamp(self, d, n, i):
        p = os.path.join(d, n)
        if not os.path.lexists(p):
            open(p, 'w').close()
        os.utime(p, (self.T0 + 10 * i, self.T0 + 10 * i))

    def run(self, which, args, case):
        """status, the recipes' lines in their order, the files afterwards, the files GNU make said it deleted"""
        d = self.dirs[which]
        try:
            p = subprocess.run(self.progs[which] + ['-f', 'mk', '-r'] + args + case['goals'], cwd=d, stdin=subprocess.DEVNULL,
                               stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=TIMEOUT,
                               env={'PATH': os.environ.get('PATH', '/usr/bin:/bin'), 'LC_ALL': 'C'})
        except subprocess.TimeoutExpired:
            return None
        lines, deleted = [], set()
        for line in p.stdout.decode('utf-8', 'replace').splitlines():
            if line.startswith('rm ') and not which:
                deleted |= set(line.split()[1:])
            elif not line.startswith('make'):   # the makes' own lines: the wording is each one's
                lines.append(line)
        files = set()
        for root, _, names in os.walk(d):
            files |= {os.path.relpath(os.path.join(root, n), d) for n in names}
        err = p.stderr.decode('utf-8', 'replace')
        return {'status': p.returncode, 'lines': lines, 'files': files - {'mk'}, 'deleted': deleted, 'err': err,
                'sanitizer': 'Sanitizer' in err or 'runtime error' in err}

    def pair(self, case, phase, args):
        """the two makes' results for one way of running the case, or None when there is nothing to compare"""
        self.reset(case)
        if phase == 2:                          # a first run, then some files touched and some removed, then the run
            g, o = self.run(0, [], case), self.run(1, [], case)
            if not g or not o or g['status'] < 0 or shaped_differs(g, o):
                return None                     # the first run's own comparison says so
            order = [t for t in (line.split(':', 1)[1].split(' from')[0].strip() for line in g['lines'] if ' from' in line)
                     if t in g['files']]
            base = len(case['files']) + 5
            for d in self.dirs:
                for n in g['deleted']:
                    if os.path.lexists(os.path.join(d, n)):
                        os.remove(os.path.join(d, n))
                for i, n in enumerate(order):   # what the run wrote, 10 seconds apart in the order it was written
                    if os.path.lexists(os.path.join(d, n)):
                        self.stamp(d, n, base + i)
                for i, n in enumerate(case['touch']):
                    self.stamp(d, n, base + len(order) + 5 + i)
                for n in case['rm']:
                    if os.path.lexists(os.path.join(d, n)):
                        os.remove(os.path.join(d, n))
        g, o = self.run(0, args, case), self.run(1, args, case)
        return (g, o) if g and o and g['status'] >= 0 else None     # GNU make killed by a signal is no answer


def shaped_differs(g, o):
    """what differs between GNU make's run and SurfOS's: a list of words, empty when nothing does. The files GNU make
    deleted when it ended (the middle of a chain, .INTERMEDIATE's) are no difference: SurfOS's make deletes none."""
    bad = []
    if g['status'] != o['status']:
        bad.append(f'status (GNU {g["status"]}, SurfOS {o["status"]})')
    if g['lines'] != o['lines']:
        bad.append('the recipes run' if sorted(g['lines']) != sorted(o['lines']) else 'the order of the recipes')
    if g['files'] != o['files'] - (g['deleted'] - g['files']):       # (under -n it only says rm)
        bad.append('the files afterwards')
    if o['sanitizer']:
        bad.append('a sanitizer spoke')
    return bad


def shaped_excused(case, args, g, o):
    """The classes of difference that are let pass, each by name (the account says why): the name, or None. They are
    counted and printed, never silent."""
    special = any(b.startswith(('.SECONDARY', '.INTERMEDIATE')) for b in case['blocks'])
    if '-B' in args and special and g['status'] == o['status']:
        # GNU make's order there goes by whether a file that is there has its rule from the makefile or from the
        # search, and by which of its prerequisites are missing; no rule was found that holds. It changes the order
        # of the recipes, and so which of them run before one fails; never what a -B run without a failure makes.
        return '-B with .SECONDARY or .INTERMEDIATE: the order in which files that wait and are there are made'
    if VERSION[0] < 4 and '-q' in args and (g['status'], o['status']) == (1, 2):
        return "GNU make 3.81's -q ends the run at the first target out of date; 4.3's, and this make's, only that goal"
    return None


def shaped_minimise(sh, case, phase, args):
    """the same difference with less: rules, files, goals and changes taken away one at a time while it still differs"""
    def still(c):
        r = sh.pair(c, phase, args)
        return bool(r and shaped_differs(*r))

    trials = 0
    changed = True
    while changed and trials < 300:
        changed = False
        for key in ('blocks', 'files', 'goals', 'touch', 'rm'):
            i = len(case[key]) - 1
            while i >= 0 and trials < 300:
                smaller = dict(case, **{key: case[key][:i] + case[key][i + 1:]})
                trials += 1
                if still(smaller):
                    case, changed = smaller, True
                i -= 1
    return case


def shaped_checks(count, first=1):
    """Makefiles of every shape through both makes, each run eight ways from the files as given and three ways again
    after a first run and some files touched or removed: the same status, the same recipes run in the same order,
    the same files afterwards. A difference is shown at its smallest."""
    global checks, failures
    sh = Shaped()
    pairs = shown = 0
    try:
        for seed in range(first, first + count):
            case = shaped(seed)
            for phase, runs in ((1, FIRST_RUNS), (2, SECOND_RUNS)):
                for args in runs:
                    r = sh.pair(case, phase, args)
                    if not r:
                        continue
                    checks += 1
                    pairs += 1
                    bad = shaped_differs(*r)
                    if not bad:
                        continue
                    why = shaped_excused(case, args, r[0], r[1])
                    if why:
                        EXCUSED[why] = EXCUSED.get(why, 0) + 1
                        continue
                    failures += 1
                    what = 'make ' + ' '.join(args) + (' (after a first run)' if phase == 2 else '')
                    print(f'FAIL shaped makefile {seed}: {what}: ' + ', '.join(bad))
                    shown += 1
                    if shown > SHOW:
                        continue
                    small = shaped_minimise(sh, case, phase, args)
                    g, o = sh.pair(small, phase, args)
                    print('      at its smallest: files, oldest first: ' + (' '.join(small['files']) or '(none)') +
                          '; make -f mk -r ' + ' '.join(args + small['goals']) +
                          (f'; before it a plain run, then touch {" ".join(small["touch"]) or "(nothing)"}, '
                           f'rm {" ".join(small["rm"]) or "(nothing)"}' if phase == 2 else ''))
                    for label, body in (('mk', ''.join(small['blocks'])), ('GNU', '\n'.join(g['lines'] + [g['err'].strip()])),
                                        ('SurfOS', '\n'.join(o['lines'] + [o['err'].strip()]))):
                        for line in body.splitlines():
                            print(f'        {label:6} | {line}')
                    print(f'        status: GNU {g["status"]}, SurfOS {o["status"]}; files afterwards: GNU '
                          f'{" ".join(sorted(g["files"])) or "(none)"}; SurfOS {" ".join(sorted(o["files"] - (g["deleted"] - g["files"]))) or "(none)"}')
    finally:
        sh.remove()
    return pairs


def main():
    cases = sorted(os.path.join(CORPUS, n) for n in os.listdir(CORPUS) if n.endswith('.mkt'))
    if ONLY:
        cases = [c for c in cases if os.path.basename(c)[:-4] in ONLY]
    if LIST:
        for c in cases:
            print(os.path.basename(c)[:-4])
        return 0
    if not ORACLE_PATH:
        print(f'test_make.py: no GNU make here ({ORACLE}): the comparison is skipped ({len(cases)} cases)')
        return 0
    # SurfOS's make by a path with no blank in it: $(MAKE) is the path, and a command line takes it as it is
    global BIN
    bindir = tempfile.mkdtemp(prefix='mkbin')
    BIN = os.path.join(bindir, 'make')
    os.symlink(OURS, BIN)
    try:
        shaped_pairs = 0
        for c in cases:
            run_case(c)
        if not ONLY:
            own_checks()
            generated_checks(GENERATED, FIRST)
            shaped_pairs = shaped_checks(SHAPED, FIRST)
    finally:
        shutil.rmtree(bindir, ignore_errors=True)
    print(f'test_make.py: {checks} checks: {len(cases)} cases against GNU make {VERSION[0]}.{VERSION[1]}, run by run, '
          f'{0 if ONLY else OWN} of the program itself, {0 if ONLY else GENERATED} generated makefiles rule for rule (twice each), '
          f'{0 if ONLY else SHAPED} makefiles of every shape run every way ({shaped_pairs} pairs of runs): '
          f'{failures} failed, {skipped} cases skipped')
    for what in sorted(EXCUSED):
        print(f'test_make.py: let pass in {EXCUSED[what]} runs: {what}')

    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
