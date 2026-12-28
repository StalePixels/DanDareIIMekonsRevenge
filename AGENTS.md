# DanDareIIMekonsRevenge

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/DanDareIIMekonsRevenge.nex`. `make release` builds `build/release/DanDareIIMekonsRevenge.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

`docs/map.md` has the original's data and rules. Read it before you change `src/rules/` or `src/setup/`.

| Path | What it is |
|---|---|
| `src/game/` | main memory: the state (`state.c`), time, keys and speaker (`machine.c`), the ways to the banks (`ways.c`) |
| `src/rules/` | bank `rules`, 16: a pass of the rules. `shared.h` is what it has in common with `setup` |
| `src/setup/` | bank `setup`, 19: a new game, a level, a room, the screens of the menu |
| `src/view/` | bank `view`, 17: play area and panel (`view.c`), sprites (`bodies.c`), menu, stars and dust (`front.c`) |
| `src/flow/` | bank `flow`, 18: the loads, the menu, a game, its ends |
| `data/back.bin` | our two walls, 64 by 64 pixels each, in page `own`, 43. `tools/art/tiles.py` writes it |
| `tools/art/` | the programs that paint: tiles and walls, figures, loading screen |
| `tools/map/` | the map of the original, and tools that read it |

`src/game/pages.h` has the plan of the RAM. In play the CPU sees the original from 0x6400 on at 0x0000 to 0x7FFF, and `ORIG()` reads it at its own addresses. The rules keep the room, its flags and its bits (`tile`, `flag`, `lit`) in the place of the original's code, which nothing runs. `TAB()` reads the small tables, copied to main memory, from 0xF730 on only. The door's tiles are below that, and have a copy of their own.

**Rules and picture.** The rules change the state and say in `shown[]` and `changed[]` which cell has which tile. They never draw. The view reads the state and never changes it. `lit` has the play area with one bit for each pixel, as the original's screen had it. It is part of the rules: a shot stops at the first lit pixel.

**Time.** A pass is 3 steps of 1/50 s, as in the original. The interrupt counts steps, and at 60 Hz 5 of them take 6 frames. The game runs one step, waits for the next one, and draws. `bodies_draw` puts everybody between his old place and his new one in each step.

**In front.** A tile from 7 up hides who is behind it. Layer 2 palette indexes from `FRONT`, 64, have the priority bit, so the hardware shows them over the sprites. Index 0 is air. A tile that is not solid and mostly black has index 0 for its black, so that one can see who is behind it.

**Sprites.** A figure is four 8-bit patterns. The loader cuts them. Each body has two sets of patterns and gets a new figure in the one that does not show.

**Two Layer 2 pictures.** A room is drawn on the hidden one, then shown. A changed cell is drawn on the one that shows.

**Sound.** All sound is the speaker, with the times of the original's own loops. The sounds in which the original stands still do so here too, at 3.5 MHz.

### Rules for a change

- A change in `src/rules/` or `src/setup/` must stay equal to the original: run `test/rules/rules.py`.
- Those files, and `state.c`, also compile on a computer with `-DHOST`. Keep the Next out of them.
- The order in which the rules take random numbers is part of the game.
- Faults of the original that a player can see stay, with a comment.
- Only main memory names a function of a bank. Go through `rules()` and `view()`.
- The colour numbers in `src/view/inside.h` and in `tools/art/colours.py` are the same. Change both.
- After a change in `tools/art/`, run the program, then `tools/masks.py palette SET FILE` and `tools/masks.py make`.
- The files with `#pragma max_allocs_per_node` have the same code in a debug and a release build. Keep it so: the code that zsdcc makes can differ with the depth of its search, and be wrong with one of them.
- `make` does not compare the pages of the banks with `src/game/pages.h`. Do it yourself.
- An index into an array of a 16K bank makes z80asm warn "integer range". The sites with `WORKAROUND(z88dk #3217)` say what to do.
