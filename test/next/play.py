#!/usr/bin/env python3
"""Plays on the emulated Next, and runs each pass again with the same rules on this computer.

    play.py [who=2] [seed=N] [passes=N]     the shell variables are those of next.py
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.realpath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
from orig import MEM  # noqa: E402

work = os.path.join(TOP, 'build', 'test')
os.makedirs(work, exist_ok=True)
open(work + '/memory.bin', 'wb').write(MEM)
subprocess.run(['cc', '-DHOST', '-O1', '-w', '-I' + TOP + '/src', '-o', work + '/replay', HERE + '/replay.c']
               + [TOP + '/src/' + f for f in ('rules/rules.c', 'setup/setup.c', 'game/state.c')], check=True)
sizes = subprocess.run([work + '/replay', 'sizes'], capture_output=True, text=True).stdout
args = ['rules', '46'] + [a for a in sys.argv[1:] if a != 'again'] + ['sizes=' + sizes]
if 'again' not in sys.argv:
    subprocess.run([sys.executable, HERE + '/next.py'] + args, check=False)
tag = 'rules' + ''.join('-' + a.replace('=', '') for a in args[2:])
sys.exit(subprocess.run([work + '/replay', work + '/memory.bin', os.path.join(work, 'work', tag, 'rules.log')]).returncode)
