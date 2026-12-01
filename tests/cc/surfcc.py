#!/usr/bin/env python3
"""SurfOS's own toolchain in the place of GCC and GNU ld in the Makefile's rules (11/30/26, the C toolchain, track rt).

    surfcc.py cc CC [--log FILE] -- the arguments the Makefile gives gcc
    surfcc.py ld LD LIBCC [--log FILE] -- the arguments the Makefile gives ld

make TC=surf builds the user programs with $(BUILD)/host/tc/cc and ld (the toolchain as host tools) instead of GCC
and GNU ld. The Makefile's rules are written for GCC: "$(CC) $(USER_CFLAGS) -c x.c -o x.o", with two dozen options
of GCC's that SurfOS's cc does not have and, by its own rule, refuses. This file stands between them, as
tests/host/ld/tcld.py does for TC_LD. It turns a command line for GCC into one for cc, and nothing is passed over
in silence either way:

  - what cc takes goes through: -c -S -E -o -I -D -U -w -Wall -g -O... and the files;
  - -idirafter dir becomes a -I dir after the others (cc has one list, searched in order);
  - the options that only say what cc always does or never does are dropped, each named in DROPPED below with
    its reason (-m32, -march=i486, -ffreestanding, -fno-pie, ...);
  - -MMD -MP: cc writes no dependency file, so this script writes x.d beside x.o as GCC would, from the files
    cc -E names, with the compiler and this script among them (the rules' own "-include x.d" lines read it);
  - -msse2 and its kin are refused with status 3 and "out by decision": a program that needs SSE is not for
    this compiler (the brief), and the Makefile's TC=surf list should not have asked for it;
  - anything else is an error of this script's (status 2): a new option in a rule must be given a place here.

For ld: "-m elf_i386", "-nostdlib" and "-T user/user.ld" are dropped (that layout is the linker's own), libcc.a is
added after the last library (the compiler's code calls its divisions; GCC's objects never needed it), and any
other option SurfOS's ld does not have is an error here.

Every run is bounded (300 s of processor time, and a clock; memory is the container's bound: in Docker the i386
tools run under qemu-user, which reserves 4 GB of addresses and cannot start under RLIMIT_AS) and, with --log,
written down: a line of JSON with the
source, the output, the status, the seconds, the largest memory and what the tool said. tests/cc/surfsort.py
reads that file for the survey of what builds.
"""
import json
import os
import re
import resource
import subprocess
import sys
import time

SECONDS = 300

# GCC's options that cc has no use for, each with why dropping it changes nothing
DROPPED = {
    '-m32': 'cc writes for the i386 and nothing else',
    '-march=i486': 'cc writes for the i486 and its x87',
    '-ffreestanding': 'the headers are named by -I; cc is hosted (main may end without a return)',
    '-fno-builtin': 'cc has no builtins but the ones the headers name',
    '-nostdlib': 'compiling: nothing is linked; linking is surfcc.py ld',
    '-nostdinc': 'the host has no /initrd/include; every folder is named by -I',
    '-fno-pie': 'cc writes no position independent code',
    '-fno-pic': 'cc writes no position independent code',
    '-fno-stack-protector': 'cc has none',
    '-fno-asynchronous-unwind-tables': 'cc writes none',
    '-fcf-protection=none': 'cc has none',
    '-mno-sse': 'cc uses the x87 only',
    '-mno-sse2': 'cc uses the x87 only',
    '-mno-mmx': 'cc uses the x87 only',
    '-fno-strict-aliasing': 'cc has no optimiser',
    '-fno-omit-frame-pointer': 'every function of cc has a frame',
    '-fno-tree-loop-distribute-patterns': 'cc has no optimiser',
    '-ffunction-sections': 'what cc does about sections is its own',
    '-fdata-sections': 'what cc does about sections is its own',
    '-Wno-main': 'cc has no such warning',
}
# -MMD -MP: cc writes no dependency file, so this script does (dependencies() below): from what cc -E says it read
DEPENDENCIES = ('-MMD', '-MP')
# These change what a program means, so dropping one must be seen: said once a file on stderr and kept in the log.
NOTED = {
    '-fgnu89-inline': 'cc gives inline its C99 meaning: a function that is inline in one file and called from another '
                      'needs an extern declaration there, where GNU89 made every such definition external',
}
REFUSED = ('-msse', '-mfpmath=sse', '-march=pentium', '-mavx')


def bounds():
    resource.setrlimit(resource.RLIMIT_CPU, (SECONDS, SECONDS + 5))


def run(cmd, log, record, env=None):
    t0 = time.time()
    before = resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss
    try:
        r = subprocess.run(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                           timeout=SECONDS + 10, preexec_fn=bounds, env=env)
        status, out, err = r.returncode, r.stdout, r.stderr
    except subprocess.TimeoutExpired as e:
        status, out, err = 124, e.stdout or b'', (e.stderr or b'') + b'\nsurfcc: no end after %d s\n' % SECONDS
    except OSError as e:
        status, out, err = 127, b'', f'surfcc: {cmd[0]}: {e.strerror}\n'.encode()
    sys.stdout.buffer.write(out)
    sys.stderr.buffer.write(err)
    if log:
        record.update(status=status, seconds=round(time.time() - t0, 2),
                      maxrss_kb=max(resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss, before),
                      said=err.decode('utf-8', 'replace')[-6000:], command=' '.join(cmd))
        with open(log, 'a') as f:
            f.write(json.dumps(record) + '\n')
    return status if status >= 0 else 128 - status


MARKER = re.compile(r'^# \d+ "((?:[^"\\]|\\.)*)"')


def dependencies(tool, command, source, output, env):
    """What GCC's -MMD -MP writes beside x.o, x.d: the object depends on every file the preprocessor read, and each
    header has a rule of its own with nothing in it, so that one taken away later stops no build. cc -E names the
    files in its line markers (# 12 "file"). The compiler and this script are named too: a tree built by an older
    cc is built again. Without it make would not know a header from a comment, and a TC=surf tree would go stale."""
    d = output[:-2] + '.d'
    try:
        r = subprocess.run([tool] + command + ['-E', '-o', d + '.tmp'], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, timeout=SECONDS + 10, preexec_fn=bounds, env=env)
        if r.returncode != 0:
            raise OSError(f'cc -E: status {r.returncode}')
        names = []
        with open(d + '.tmp', encoding='utf-8', errors='replace') as f:
            for line in f:
                m = MARKER.match(line)
                if m:
                    name = re.sub(r'\\(.)', r'\1', m.group(1))
                    if name not in names and name != source and not name.startswith('<'):
                        names.append(name)
        os.unlink(d + '.tmp')
        if any(c in n for n in names + [source, output] for c in ' \t$#:\\'):
            raise OSError('a name with a character a makefile cannot hold')
        with open(d + '.new', 'w') as f:
            f.write(f'{output}: ' + ' \\\n  '.join([source] + names + [tool, sys.argv[0]]) + '\n')
            for n in names:
                f.write(f'{n}:\n')
        os.replace(d + '.new', d)
    except (OSError, subprocess.TimeoutExpired) as e:
        print(f'surfcc: {output}: no dependency file written ({e}): make will not see a header of {source} change',
              file=sys.stderr)


def take_log(args):
    log = None
    if args and args[0] == '--log':
        log, args = args[1], args[2:]
    if not args or args[0] != '--':
        sys.exit(__doc__)
    return log, args[1:]


def cc(tool, args):
    log, args = take_log(args)
    out, later, sources, notes, output, wants_d = [], [], [], [], None, False
    i = 0
    while i < len(args):
        a = args[i]
        i += 1
        if a in ('-c', '-S', '-E', '-w', '-Wall', '-g', '-s') or a.startswith('-O'):
            out.append(a)
        elif a in ('-o', '-I', '-D', '-U', '-L', '-l'):
            if i == len(args):
                sys.exit(f'surfcc: {a} has no value')
            if a == '-o':
                output = args[i]
            out += [a, args[i]]
            i += 1
        elif a[:2] in ('-I', '-D', '-U', '-L', '-l', '-o'):
            out.append(a)
        elif a == '-idirafter':
            if i == len(args):
                sys.exit('surfcc: -idirafter has no value')
            later += ['-I', args[i]]
            i += 1
        elif a in DROPPED:
            pass
        elif a in DEPENDENCIES:
            wants_d = True
        elif a in NOTED:
            notes.append(a)
        elif a.startswith(REFUSED):
            print(f'surfcc: {a}: out by decision: SurfOS\'s cc writes for the i486 and its x87, and this program is '
                  'built for SSE', file=sys.stderr)
            if log:
                with open(log, 'a') as f:
                    f.write(json.dumps({'tool': 'cc', 'sources': [x for x in args if not x.startswith('-')][-1:],
                                        'output': output, 'status': 3, 'said': f'out by decision: {a}'}) + '\n')
            return 3
        elif a.startswith('-'):
            sys.exit(f'surfcc: {a}: no place for this option of GCC\'s in tests/cc/surfcc.py: give it one')
        else:
            sources.append(a)
            out.append(a)
    env = dict(os.environ)
    env.setdefault('SURFCC_INCLUDE', 'user/include')
    status = run([tool] + out + later, log, {'tool': 'cc', 'sources': sources, 'output': output, 'notes': notes}, env)
    if status == 0 and wants_d and '-c' in out and output and output.endswith('.o') and len(sources) == 1:
        command, skip = [], False
        for x in out + later:               # the same command without -c and -o x.o
            if skip or x == '-c':
                skip = False
            elif x == '-o':
                skip = True
            elif not (x.startswith('-o') and len(x) > 2):
                command.append(x)
        dependencies(tool, command, sources[0], output, env)
    return status


def ld(tool, libcc, args):
    log, args = take_log(args)
    out, output = [], None
    i = 0
    while i < len(args):
        a = args[i]
        i += 1
        if a in ('-m', '-T'):
            if i == len(args) or (a == '-m' and args[i] != 'elf_i386') or (a == '-T' and args[i] != 'user/user.ld'):
                sys.exit(f'surfcc: ld {a} {args[i] if i < len(args) else ""}: only -m elf_i386 and -T user/user.ld are known here')
            i += 1
        elif a == '-nostdlib':
            pass
        elif a in ('--gc-sections', '-s', '-M'):
            out.append(a)
        elif a in ('-o', '-L', '-l', '-e'):
            if i == len(args):
                sys.exit(f'surfcc: ld {a} has no value')
            if a == '-o':
                output = args[i]
            out += [a, args[i]]
            i += 1
        elif a.startswith('-'):
            sys.exit(f'surfcc: ld {a}: no place for this option of GNU ld\'s in tests/cc/surfcc.py: give it one')
        else:
            out.append(a)
    if libcc not in out:
        out.append(libcc)
    return run([tool] + out, log, {'tool': 'ld', 'sources': [a for a in out if not a.startswith('-') and a != output],
                                   'output': output})


def main(argv):
    if len(argv) >= 4 and argv[1] == 'cc':
        return cc(argv[2], argv[3:])
    if len(argv) >= 5 and argv[1] == 'ld':
        return ld(argv[2], argv[3], argv[4:])
    sys.exit(__doc__)


if __name__ == '__main__':
    sys.exit(main(sys.argv))
