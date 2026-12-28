#!/usr/bin/env python3
"""The rules beside the original's own code, with the same keys and random numbers.

    rules.py [PASSES [FIRST SEED [RUNS]]]     30000 passes from seed 1 on, 10 runs at a time

Even seeds play Dan and odd ones the Mekon, and the next game of a run the other one.
"""
import concurrent.futures
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.realpath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
from orig import MEM  # noqa: E402


def main():
    passes, first, runs = (sys.argv[1:] + ['30000', '1', '10'][len(sys.argv) - 1:])[:3]
    work = os.path.join(TOP, 'build', 'test')
    os.makedirs(work, exist_ok=True)
    open(work + '/memory.bin', 'wb').write(MEM)
    subprocess.run(['cc', '-DHOST', '-O2', '-w', '-I' + TOP + '/src', '-o', work + '/compare', HERE + '/compare.c', HERE + '/host.c']
                   + [TOP + '/src/' + f for f in ('rules/rules.c', 'setup/setup.c', 'game/state.c')], check=True)

    def one(seed):
        return subprocess.run([work + '/compare', work + '/memory.bin', passes, str(seed)], capture_output=True, text=True)
    bad = 0
    with concurrent.futures.ThreadPoolExecutor(5) as pool:
        for r in pool.map(one, range(int(first), int(first) + int(runs))):
            bad |= r.returncode
            print(r.stdout, end='')
    return bad


if __name__ == '__main__':
    sys.exit(main())
