#!/usr/bin/env python3
"""The Makefile's TC=surf switch changes nothing until it is asked for (11/30/26, the C toolchain, track rt).

    python3 tests/cc/test_tcsurf.py        (make unittest, where make is GNU make 4 or later: the build's container)

make TC=surf builds the user programs with SurfOS's own toolchain, into build/surf/. The switch is two blocks of
the Makefile between marker lines ("# ---- TC=surf" ... "# ---- (the end of TC=surf's block)"). Held to here:

  - Without TC the build is what it was: the commands make would run for the kernel, the images and the user
    programs, every one of them (make -n -B), are the same lines with the two blocks cut out of the Makefile.
  - Any other value of TC is refused, and TC=surf together with TC_LD.
  - With TC=surf the build folder, the images' folder, the USB image's and the two test folders are build/surf's,
    so nothing of such a tree is a normal tree's: the kernel, the initrds, the test disk, libsurf.a and the USB
    image are all named under them, and the Makefile names no other folder of build/ outright.

Nothing is built: make only says what it would do. Each make here runs without the variables of the make that
started this test (MAKEFLAGS), so the lines compared are a plain "make"'s.
"""
import os
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
MAKE = os.environ.get('MAKE_FOR_TEST') or 'make'
BEGIN, END = '# ---- TC=surf', "# ---- (the end of TC=surf's block)"
PRINT = ('tcsurf-says: ; @echo BUILD=$(BUILD) IMAGES=$(IMAGES) KERNEL=$(KERNEL) INITRD=$(INITRD) DISKIMG=$(DISKIMG) '
         'USER_LIB=$(USER_LIB) USB_DIR=$(USB_DIR) USB_IMAGE=$(USB_IMAGE) USB_INITRD=$(USB_INITRD) USB_TESTDIR=$(USB_TESTDIR) '
         'WEB_TESTDIR=$(WEB_TESTDIR)')


def make(*args):
    env = {k: v for k, v in os.environ.items() if k not in ('MAKEFLAGS', 'MFLAGS', 'MAKELEVEL', 'MAKEOVERRIDES')}
    return subprocess.run([MAKE] + list(args), cwd=REPO, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, text=True, timeout=600)


def version():
    m = re.search(r'GNU Make (\d+)\.(\d+)', make('--version').stdout)
    return (int(m.group(1)), int(m.group(2))) if m else (0, 0)


def without_the_switch():
    """the Makefile's text with the marked blocks cut out, and how many there were"""
    keep, inside, blocks = [], False, 0
    for line in (REPO / 'Makefile').read_text(encoding='utf-8').splitlines(keepends=True):
        if not inside and line.startswith(BEGIN):
            inside, blocks = True, blocks + 1
        elif inside and line.startswith(END):
            inside = False
        elif not inside:
            keep.append(line)
    if inside:
        raise AssertionError('a TC=surf block of the Makefile has no end marker')
    return ''.join(keep), blocks


def said(*args):
    """the variables as a make with these arguments has them"""
    r = make('-n', '--eval', PRINT, *args, 'tcsurf-says')
    line = [l for l in r.stdout.splitlines() if l.startswith('echo BUILD=')]
    if r.returncode != 0 or len(line) != 1:
        raise AssertionError(f'make {" ".join(args)} did not say its folders:\n{r.stdout[-1500:]}')
    return dict(w.split('=', 1) for w in line[0].split()[1:])


@unittest.skipUnless(version() >= (4, 0), 'make here is older than GNU make 4 (the build\'s container has 4.3)')
class Switch(unittest.TestCase):
    def test_without_TC_the_commands_are_the_same(self):
        text, blocks = without_the_switch()
        self.assertEqual(blocks, 2, 'the Makefile should have two TC=surf blocks: the folders at the top, the switch')
        self.assertNotIn('TC_SURF', text)
        with tempfile.NamedTemporaryFile('w', suffix='.mk', encoding='utf-8') as f:
            f.write(text)
            f.flush()
            args = ['-n', '-B', 'O=0', 'SURFOS_REV=0123456789ab', 'SURFOS_DIRTY=no', 'all', 'images', 'user']
            now, cut = make(*args), make('-f', f.name, *args)
        self.assertEqual(now.returncode, 0, now.stdout[-2000:])
        self.assertEqual(cut.returncode, 0, cut.stdout[-2000:])
        a, b = now.stdout.splitlines(), cut.stdout.splitlines()
        self.assertGreater(len(a), 1500, 'make -n -B said too little to be the whole build')
        first = next((i for i in range(min(len(a), len(b))) if a[i] != b[i]), None)
        if first is not None or len(a) != len(b):
            i = first if first is not None else min(len(a), len(b))
            self.fail(f'{len(a)} lines with the switch, {len(b)} without; the first that differs is line {i + 1}:\n'
                      f'  with:    {a[i] if i < len(a) else "(none)"}\n  without: {b[i] if i < len(b) else "(none)"}')
        print(f'test_tcsurf: without TC, make -n -B all images user is the same {len(a)} lines with and without the switch')

    def test_other_values_are_refused(self):
        for args, word in ((['TC=gcc'], 'only TC=surf'), (['TC=surfos'], 'only TC=surf'), (['TC=surf gcc'], 'only TC=surf'),
                           (['TC=surf', 'TC_LD=tests/host/ld/tcld.py'], 'TC=surf and TC_LD=')):
            r = make('-n', *args, 'user')
            self.assertNotEqual(r.returncode, 0, f'make {" ".join(args)} was taken')
            self.assertIn(word, r.stdout)

    def test_a_TC_surf_tree_is_its_own(self):
        normal = said('O=0')
        self.assertEqual(normal['BUILD'], 'build/O0')
        self.assertEqual(normal['IMAGES'], 'build/images')
        for level in ('0', '2'):
            # -o: the included stamp is not made for this look (it would build the host tools)
            surf = said('TC=surf', f'O={level}', '-o', f'build/surf/O{level}/host/tc/surf-tools.mk')
            self.assertEqual(surf['BUILD'], f'build/surf/O{level}')
            self.assertEqual(surf['IMAGES'], 'build/surf/images')
            for name in ('KERNEL', 'USER_LIB', 'USB_INITRD'):
                self.assertTrue(surf[name].startswith(f'build/surf/O{level}/'), f'{name} is {surf[name]}')
            for name in ('INITRD', 'DISKIMG'):
                self.assertTrue(surf[name].startswith('build/surf/images/'), f'{name} is {surf[name]}')
            for name in surf:                   # the USB image's folder and the two test folders among them
                self.assertTrue(surf[name].startswith('build/surf/'), f'{name} is {surf[name]}')
            self.assertFalse(set(surf.values()) & set(normal.values()), 'a file of both trees')
        # every folder the Makefile names outright is one of those: a new "build/..." in it must be given a place
        named = set(re.findall(r'^[A-Z_]+ *[:?]?= *(build/[^ \n]*)', without_the_switch()[0], re.M))
        self.assertEqual(named, {'build/O$(O)', 'build/images', 'build/usb', 'build/usb-test/O$(O)', 'build/web-test/O$(O)'})


if __name__ == '__main__':
    unittest.main(verbosity=1)
