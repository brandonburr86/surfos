"""The guiapps scenario's checks of programs built on SurfOS itself (12/10/26, the C toolchain on the laptop's image;
docs/USB-BOOT.md section 19). The Driver is gui_apps_scenario.py's. In the Terminal, on the data stick: a program
written with edit (typed, Ctrl+S, Ctrl+Q), built by cc and run; Mines built from its own sources (user/wmines, put on
the stick here with a makefile of four objects) by SurfOS's make and cc, started with & and its window found with its
field covered and its status line, then closed by its close button; /initrd/share/cc/window copied to the stick, built
by make, and greet started: its window, titled Greet, with its line; a name typed and Enter greets it, and the close
button ends it. Last, ps finds neither program. readback() finds both programs on the stick as i386 ELF executables.
The checks leave the desktop as they found it (the programs ended, the stick unmounted, the Terminal closed), also when
one fails."""
import os

import gui_apps_term as term
from gui_apps_scenario import PAPER, INK, TEAL, MUTED
from gui_apps_games import Game, PARK, COVER
from gui_apps_win import answered

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MINES = ('main', 'mines', 'view', 'window')


def _stick():
    files = {}
    src = os.path.join(ROOT, 'user', 'wmines')
    for name in sorted(os.listdir(src)):
        if name.endswith(('.c', '.h')):
            with open(os.path.join(src, name), 'rb') as f:
                files['cc/wmines/' + name] = f.read()
    objs = ' '.join(o + '.o' for o in MINES)
    files['cc/wmines/Makefile'] = f'wmines: {objs}\n\tcc -o wmines {objs}\n'.encode()
    return files


STICK = _stick()
# typed through QEMU's keys (qemu-usb.py's keys(): '<' opens a key's name there, and a backslash is an escape), so
# the header is named in quotes, which looks in the system's headers too
EDITED = ['#include "stdio.h"', 'int main(void) {', 'puts("edited on SurfOS");', 'return 0;', '}']
BUILD_TIMEOUT = 240         # Mines' four sources at -O0 under emulation in a busy container


def built(rows, program):
    """make's link line for program, and the prompt after the last line"""
    return any(r.endswith(f'cc -o {program} ' + ' '.join(o + '.o' for o in MINES)) or r == f'cc -o {program} {program}.o'
               for r in rows) and term.prompted(rows)


def edit_build_run(d, grid):
    d.keys('edit /usb1p1/cc/edited.c\n')
    d.vm.pump(2.0)
    for line in EDITED:
        d.keys(line + '\n')
    d.key('ctrl-s')
    d.vm.pump(1.0)
    d.key('ctrl-q')
    d.require('cc: edit saves a program and leaves to the prompt',
              term.wait_rows(d, grid, lambda rows: term.prompted(rows) and not any('Ctrl+Q' in r for r in rows), 20)
              is not None)     # the editor's screen, with its line of keys, has gone
    term.run(d, grid, 'cc: the program just written is built by cc and runs',
             'cc /usb1p1/cc/edited.c -o /usb1p1/cc/edited && /usb1p1/cc/edited',
             lambda rows: 'edited on SurfOS' in rows and term.then_prompt(rows, 'edited on SurfOS'),
             'guiapps-cc-edited.png', timeout=60)


def mines(d, grid, state):
    term.run(d, grid, 'cc: make builds Mines from its sources on the stick with SurfOS\'s cc',
             'cd /usb1p1/cc/wmines; make', lambda rows: built(rows, 'wmines'), 'guiapps-cc-make-mines.png',
             timeout=BUILD_TIMEOUT)
    g = Game(d, './wmines', 'Mines', 692, 436)
    d.keys('./wmines &\n')
    s = d.visible('cc: the Mines built here opens its window', lambda s: g.find(s) is not None, timeout=20)
    state['open'] = g
    g.at = g.find(s)
    d.move(*PARK)
    fx, fy = (692 - 400) // 2, 34 + (436 - 34 - 22 - 320) // 2
    d.visible('cc: the Mines built here shows its field covered and how to begin',
              lambda s: g.pixel(s, fx + 3, fy + 3) == COVER and g.status('10 mines in 10 by 8: click a cell to begin')(s),
              'guiapps-cc-mines.png')
    g.close_button()
    d.visible('cc: its close button closes it', g.gone, timeout=15)
    state['open'] = None
    d.move(*PARK)


def greet(d, grid, state):
    term.run(d, grid, 'cc: the window example is copied from /initrd/share/cc and built by make',
             'cp -r /initrd/share/cc/window /usb1p1/cc/greet; cd /usb1p1/cc/greet; make',
             lambda rows: built(rows, 'greet'), timeout=BUILD_TIMEOUT)
    g = Game(d, './greet', 'Greet', 420, 170)
    d.keys('./greet\n')                             # the foreground job: its window takes the focus
    s = d.visible('cc: greet opens its window, titled Greet, with the focus', lambda s: g.find(s, True) is not None,
                  timeout=20)
    state['open'] = g
    g.at = g.find(s)
    d.move(*PARK)
    d.visible('cc: greet shows its line', lambda s: any(g.text(s, x, y, 'A program built on SurfOS', INK)
                                                        for y in range(4, 40) for x in range(8, 18)),
              'guiapps-cc-greet.png')
    d.keys('Brandon\n')
    d.visible('cc: a name typed and Enter greets it', lambda s: any(
        g.text(s, x, y, 'Hello, Brandon!', INK) for y in range(40, 140) for x in range(8, 18)),
        'guiapps-cc-greet-hello.png')
    g.close_button()
    d.visible('cc: its close button ends greet, and its window goes', g.gone, timeout=15)
    state['open'] = None
    d.require('cc: the Terminal\'s prompt comes back', term.wait_rows(d, grid, term.prompted, 15) is not None)


def checks(d):
    grid = term.Grid()
    state = {}
    try:
        d.move(*PARK)
        d.key('ctrl-t')
        d.visible('cc: Ctrl+T opens the Terminal', d.title('Terminal'))
        d.require('cc: the Terminal shows its prompt', term.wait_rows(d, grid, term.prompted, 30) is not None)
        d.keys('mount usb1p1\n')
        state['mounted'] = True
        d.require('cc: the data stick mounts', term.wait_rows(
            d, grid, lambda rows: any('usb1p1 on /usb1p1' in r for r in rows), 30) is not None)
        edit_build_run(d, grid)
        mines(d, grid, state)
        greet(d, grid, state)
        for program in ('wmines', 'greet'):
            d.keys(f'ps | grep -c {program}\n')
            d.require(f'cc: ps finds no {program}', term.wait_rows(
                d, grid, lambda rows: answered(rows, f'ps | grep -c {program}', '0')) is not None)
        state['done'] = True
    finally:
        if not state.get('done') and d.outdir:
            d.vm.screen().png(os.path.join(d.outdir, 'guiapps-cc-at-failure.png'))
        try:
            tidy(d, grid, state)
        except AssertionError:
            pass


def tidy(d, grid, state):
    g = state.get('open')
    if g is not None and g.at is not None:
        for _ in range(3):
            if g.gone(d.vm.screen()):
                break
            g.close_button()
            if term.dialog_up(d, d.vm.screen(), 'End the program?'):
                d.key('right')
                d.key('ret')
            d.vm.wait_screen(g.gone, 5, interval=0.2)
    if state.get('mounted'):
        d.keys('cd /; umount /usb1p1\n')
        term.wait_rows(d, grid, term.prompted, 15)
    term.close_terminal(d)


def readback(d, stick, helpers):
    for path in ('cc/wmines/wmines', 'cc/greet/greet', 'cc/edited'):
        try:
            data = helpers['read_fat32'](stick, path)
        except Exception:
            data = None
        ok = data is not None and data[:4] == b'\x7fELF' and data[4] == 1 and data[16] == 2 and data[18] == 3
        d.check(f'cc: {path} on the stick is an i386 ELF program SurfOS built', ok)
