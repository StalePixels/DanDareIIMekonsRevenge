#!/usr/bin/env python3
"""Compares the sprites that the loader cut, in the RAM of the emulated Next, with the
painted figures in art/figures. The shell variables are those of next.py."""
import glob
import os
import subprocess
import sys

from PIL import Image

HERE = os.path.dirname(os.path.realpath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
CUT = 7 * 8192                          # pages 59 to 65 are the pictures, 66 to 73 the sprites

subprocess.run([sys.executable, HERE + '/next.py', 'figures', '19'], check=False)
ram = open(os.path.join(TOP, 'build', 'test', 'work', 'figures', 'figures.bin'), 'rb').read()
files = sorted(glob.glob(os.path.join(TOP, 'art', 'figures', '*.png')))
wrong = []
for n, name in enumerate(files):
    im = bytes(Image.open(name).getdata())
    want = b''
    for k in range(4):
        for y in range(16):
            row, x = y + (16 if k & 2 else 0), 16 if k & 1 else 0
            want += im[row * 32 + x:row * 32 + x + 16] if row < 24 else b'\xe3' * 16
    if im not in ram[:CUT] or want != ram[CUT + n * 1024:CUT + n * 1024 + 1024]:
        wrong.append(os.path.basename(name))
print(len(files), 'figures, wrong:', wrong or 'none')
sys.exit(bool(wrong) or len(files) != 62)
