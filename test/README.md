# Tests

All of them need the original in `original/`, Python 3.9 or later and a C compiler (`cc`). Their output goes to `build/test/`.

| Test | What it checks |
|---|---|
| `rules/rules.py [PASSES [SEED [RUNS]]]` | The rules, on this computer, beside the original's own code in a small Z80 emulator (`rules/z80.h`). Both get the same keys and random numbers, and jump from room to room. After each pass the room, everybody, the shots, the souls, the score, the clock and every lit pixel must be equal |
| `rules/original.lua`, `rules/ends.lua` | Probes for the original in a +3 in MAME: the time of a pass, and of the ends |
| `next/play.py [who=2] [seed=N] [passes=N]` | Passes on the Next with keys at random, and each pass again with the same rules on this computer. The state must be equal |
| `next/figures.py` | The sprites that the loader cut, in the RAM of the Next, against the painted figures |
| `next/next.py speed SECONDS` | The lines of the screen that each step takes, and the steps that come late |
| `next/next.py look SECONDS [at=SECONDS_SECONDS]` | Pictures of the menu and of play |
| `next/next.py ends SECONDS scene=won` | Pictures of an end: `level`, `won`, `late`, `record`, `over` |
| `next/next.py tour SECONDS rooms=F3_12` | A picture of each room |
| `../tools/map/check.py` | Every item of the map of the original |

The tests on the Next start the NEX from NextZXOS on a copy of the SD card and read its memory through the link map. They need `DANDARE2_HARNESS`, the folder of pinesy-harness. `DANDARE2_BUILD` is `release` or `debug`.
