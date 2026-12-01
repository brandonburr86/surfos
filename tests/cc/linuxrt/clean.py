#!/usr/bin/env python3
"""A program of the Linux shim started as SurfOS starts one: with descriptors 0, 1 and 2 and no other (11/30/26).

    tests/cc/linuxrt/clean.py PROGRAM [ARGUMENT...]

The shim gives a program SurfOS's 16 descriptors by their numbers: the 17th is refused. Whatever its parents left
open counts against those. In the build's container on a Mac every program in the chain that started this one
leaves three behind (the emulator's own, never closed on exec), so the shim's self test passed from make and
failed from make under a shell under timeout: 12 taken before it began, and no room for a pipe once 16 were
tried. Python closes all but the first three in a child it starts, which is all this file is for; the corpus's
harness (run.py) starts its programs the same way. The status is the program's, or 128 and the signal's number
when one ended it, as a shell says it.
"""
import subprocess
import sys

if len(sys.argv) < 2:
    sys.exit(__doc__)
status = subprocess.run(sys.argv[1:], close_fds=True).returncode
sys.exit(status if status >= 0 else 128 - status)
