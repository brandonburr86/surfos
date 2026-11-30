#!/usr/bin/env python3
"""The headers of the sysroot stand by themselves (11/22/26, the C toolchain, track rt).

    python3 tests/cc/test_sysroot.py        (make unittest; HOSTCC names the compiler, cc otherwise)

/initrd/include is user/include as tools/mkimage.py headers copies it: on SurfOS there is no kernel tree beside it,
so the headers that only pass on to the kernel's own file (#include "../../../include/surfos/win.h") must have its
text instead. The proof is a preprocessor given the copy and nothing else: every header goes through it, and the
line markers it writes name every file it read, none of them outside the copy.
"""
import os
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
MKIMAGE = REPO / 'tools' / 'mkimage.py'
HOSTCC = os.environ.get('HOSTCC') or 'cc'
MARKER = re.compile(r'^# \d+ "([^"]*)"', re.M)


def headers(dest, src):
    return subprocess.run([sys.executable, str(MKIMAGE), 'headers', str(dest), str(src)], stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, text=True)


class Sysroot(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory(prefix='surfos-sysroot-')
        cls.copy = Path(cls.tmp.name).resolve() / 'include'
        r = headers(cls.copy, REPO / 'user' / 'include')
        assert r.returncode == 0, r.stdout

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def test_every_header_is_there(self):
        ours = sorted(p.relative_to(REPO / 'user' / 'include') for p in (REPO / 'user' / 'include').rglob('*.h'))
        copied = sorted(p.relative_to(self.copy) for p in self.copy.rglob('*.h'))
        self.assertEqual(ours, copied)
        self.assertIn(Path('setjmp.h'), copied)

    def test_nothing_points_outside(self):
        for p in self.copy.rglob('*.h'):
            self.assertNotRegex(p.read_text(encoding='utf-8'), r'#\s*include\s*"\.\.', p)

    def test_the_kernels_text_is_in_place(self):
        win = (self.copy / 'surfos' / 'win.h').read_text(encoding='utf-8')
        self.assertIn('struct win_open', win)
        self.assertEqual(win.count('#ifndef _SURFOS_WIN_H'), 1)
        # a header that was a file of its own is the same bytes
        self.assertEqual((self.copy / 'stdio.h').read_bytes(), (REPO / 'user' / 'include' / 'stdio.h').read_bytes())

    def test_a_preprocessor_reads_only_the_copy(self):
        for p in sorted(self.copy.rglob('*.h')):
            r = subprocess.run([HOSTCC, '-E', '-nostdinc', '-I', str(self.copy), '-x', 'c', str(p)], stdout=subprocess.PIPE,
                               stderr=subprocess.PIPE, text=True)
            self.assertEqual(r.returncode, 0, f'{p.relative_to(self.copy)}: {r.stderr}')
            for name in MARKER.findall(r.stdout):
                if name.startswith('<'):
                    continue                    # <built-in>, <command line>
                self.assertTrue(Path(name).resolve().is_relative_to(self.copy), f'{p.name} read {name}')

    def test_a_header_the_copy_cannot_satisfy_fails(self):
        with tempfile.TemporaryDirectory(prefix='surfos-sysroot-') as tmp:
            src, outside = Path(tmp) / 'src', Path(tmp) / 'kernel'
            src.mkdir()
            outside.mkdir()
            (outside / 'k.h').write_text('#include <not_in_the_copy.h>\nint k;\n')
            (src / 'a.h').write_text('#include "../kernel/k.h"\n')
            r = headers(Path(tmp) / 'dest', src)
            self.assertNotEqual(r.returncode, 0)
            self.assertIn('not_in_the_copy.h', r.stdout)
            (outside / 'k.h').write_text('int k;\n')
            r = headers(Path(tmp) / 'dest2', src)
            self.assertEqual(r.returncode, 0, r.stdout)
            self.assertEqual((Path(tmp) / 'dest2' / 'a.h').read_text(), 'int k;\n')
            (src / 'b.h').write_text('#include "../kernel/gone.h"\n')
            r = headers(Path(tmp) / 'dest3', src)
            self.assertNotEqual(r.returncode, 0)
            self.assertIn('gone.h', r.stdout)

    def test_the_text_put_in_ends_its_line(self):
        """a file with no newline at its end, and a declaration after the line that named it"""
        with tempfile.TemporaryDirectory(prefix='surfos-sysroot-') as tmp:
            src, outside = Path(tmp) / 'src', Path(tmp) / 'kernel'
            src.mkdir()
            outside.mkdir()
            (outside / 'k.h').write_bytes(b'#ifndef K_H\n#define K_H\nint before;\n#endif')
            (src / 'a.h').write_text('#include "../kernel/k.h"\nint after;\n')
            r = headers(Path(tmp) / 'dest', src)
            self.assertEqual(r.returncode, 0, r.stdout)
            self.assertEqual((Path(tmp) / 'dest' / 'a.h').read_text(), '#ifndef K_H\n#define K_H\nint before;\n#endif\nint after;\n')

    def test_an_include_in_a_comment_is_text(self):
        with tempfile.TemporaryDirectory(prefix='surfos-sysroot-') as tmp:
            src, outside = Path(tmp) / 'src', Path(tmp) / 'kernel'
            src.mkdir()
            outside.mkdir()
            (outside / 'k.h').write_text('int k;\n')
            text = ('/* how the kernel\'s file is named:\n#include "../kernel/k.h"\n#include "../kernel/not-there.h"\n*/\n'
                    'char *s = "/* no comment";\n#include "../kernel/k.h"\n// a line comment /* opens nothing\n'
                    '#include "../kernel/k.h"\n')
            (src / 'a.h').write_text(text)
            r = headers(Path(tmp) / 'dest', src)
            self.assertEqual(r.returncode, 0, r.stdout)
            self.assertEqual((Path(tmp) / 'dest' / 'a.h').read_text(),
                             '/* how the kernel\'s file is named:\n#include "../kernel/k.h"\n#include "../kernel/not-there.h"\n*/\n'
                             'char *s = "/* no comment";\nint k;\n// a line comment /* opens nothing\nint k;\n')

    def test_libm_is_an_archive_with_nothing_in_it(self):
        """/initrd/lib/libm.a: math is in libsurf.a, and -lm must still find a library (rootfs/share/cc/README).
        The Makefile names the built file where the sysroot is built (SYSROOT_LIBM); elsewhere there is none."""
        libm = os.environ.get('SYSROOT_LIBM')
        if not libm:
            self.skipTest('no SYSROOT_LIBM: the sysroot\'s libraries are built in Docker (devenv/build.sh unittest)')
        self.assertEqual(Path(libm).read_bytes(), b'!<arch>\n')
        r = subprocess.run(['ar', 't', libm], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        self.assertEqual((r.returncode, r.stdout, r.stderr), (0, '', ''))
        self.assertIn('GNU ar', subprocess.run(['ar', '--version'], stdout=subprocess.PIPE, text=True).stdout)


if __name__ == '__main__':
    unittest.main()
