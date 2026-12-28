# The original in its disk image

`original/Dan Dare II - Mekon's Revenge.dsk`, 214784 bytes. `tools/map/map.json` lists every item, and `tools/map/check.py` decodes each one. Addresses are those of the running game. Numbers with `0x` are hexadecimal.

## The disk

An extended DSK with 40 tracks. Track 0 has 9 sectors of 512 bytes, and each later track has 5 of 1024. In the file, a track starts with 256 bytes that are not data.

| Where | What |
|---|---|
| track 0, sector 1 | the boot code, at 0xFE00 |
| track 0, sectors 2 to 8 | the Speedlock loader, scrambled in several layers |
| track 0, sector 9 | a sector that the protection reads |
| track 1, sector 1 to track 2, sector 2 | the loading screen, plain |
| the end of track 2, sector 2 | 256 bytes with no use |
| track 2, sector 3 to track 10, sector 1 | the game, plain |
| the rest | empty |

The loader puts the game at 0x6000, moves it to 0x6400 to 0xFFFF, and starts it at 0xCA40. So byte `a` of the game is byte `a - 0x6400 + 7168` of the data from track 1 on. `tools/map/orig.py` does this. `tools/map/load.c` runs the loader itself, to prove it.

It is a 48K game. It uses no ROM, and its interrupt does nothing but wake a `HALT`.

## Memory

| Address | What |
|---|---|
| 0x5B00 | the room: a tile number for each cell, 32 to a row |
| 0x5E00 | a flag byte for each cell |
| 0x6100, 0x6120, 0x6140 | the player and two others |
| 0x6180 | the shots |
| 0x6200 | the 160 souls: room, life, and a byte that is not used |
| 0x6500 | the blocks, then the rooms |
| 0x9800, 0xA000 | tile set A: 256 pictures of 8 bytes, then 256 attributes |
| 0xA100, 0xA900 | tile set B |
| 0xAA00, 0xB200 | tile set C: menus, panel and letters. A letter is at its ASCII code |
| 0xB300 | the figures: 62 of 32 by 24 pixels, 4 bytes a row, no mask |
| 0xCA40 to 0xF783 | the code, with small tables in it |
| 0xF784 to 0xFC57 | variables with their first values, tables, texts |

## Pictures

**Tiles** are 8 by 8. The attribute has the colours. A set bit is ink.

**Figures** come in four kinds. The first figure of each kind is in the table at 0xF86E.

| Kind | First figure | Who |
|---|---|---|
| 0 | 15 | Dan on his bike |
| 1 | 31 | the Mekon on his chair |
| 2 | 0 | a Treen on a bike |
| 3 | 47 | Dan's man with a jet pack |

Within a kind: 0 to 3 face left, 4 to 6 turn, 7 to 10 face right, 11 and 12 fire, 13 and 14 are rings of a blast, 15 looks at the player. Figures 0 to 3 and 7 to 10 have the body 2 pixels further to the right each time, so a cell has four places. Kind 2 and kind 3 have no figure 15.

## Blocks and rooms

Both are chains of records: two bytes of length, then the data. The chain of blocks at 0x6500 has records 0 to 255. One byte after its end the chain of rooms starts, with records 0 to 254. A room with length 0 is not there.

**A block** is a run of tiles from a place on, 32 to a row: 0 and `n` skip `n` cells, 5, `t` and `n` put tile `t` in `n` cells, and any other byte is a tile.

**A room** is a list of three bytes: a block, and its place in a word. Bits 0 to 9 are the cell, bit 14 takes the tiles from set B, bit 15 makes them solid. Block 0xFF includes another whole room: its number is the low byte of the word. Block 0, the stars, comes last in every room.

A room is 19 rows. Tiles from 7 up are in front of everybody, a cell at a time. The cells at the left and right edges, from row 1 on, are never solid.

Rooms lie in a grid of 32 to a row: left and right are 1, up and down are 32. Room 0xF3 is the start. A room 0xD1 that is entered becomes 0xF3. Rooms 0x00, 0x20 and 0x40 are the pages and the ship of the menus, in set C.

## Tiles that move

The table at 0xF8D1 gives a tile a script or another tile. A script is a row of tiles between two 0xFE, one step each 8 passes. The tiles in the list at 0xF93B start at a random step. The menus use the table at 0xF8FF.

The table at 0xF906 changes tile pictures in place, once a pass: 1 rolls up, 2 rolls down, 4 rolls a pixel to the right, 3 gives the attribute the next ink of the list at 0xF92E.

## Texts

From 0xFA3F: the width, the number of lines, the characters, 0. `#` starts a new line. `n` and `p` put in the text at 0xFBEC, or the name of the player's side at 0xFBF4 (Dan) or 0xFBF9 (the Mekon). There are two windows: the top left corner, and, when that is in use, the bottom right. A text stays for 70 passes. With both in use it is lost.

## Time

A pass has three parts, and each waits for the interrupt: 3/50 s, in every room. In each part one of the three figures is drawn, the crusher moves one cell, and the clock counts.

## The rules of a pass

In this order. A random number is `seed = seed * 41 + 1`, 16 bits, and the high byte is the number.

1. The others in the room think and move. Then five of the 160 souls that are elsewhere get their turn.
2. The player moves, takes something, fires. He can leave the room, and then the pass ends.
3. Everybody gets his figure.
4. The player touches somebody: with a random number from 240 up he loses 8 energy.
5. Part 1: the crusher, the pulses in the shafts, the shots, the clock, the floors, the guns in the walls.
6. Part 2: an extra life, the crusher, the moving tiles, the pulses, the clock.
7. Part 3: what a shot hit, the charger, the crusher, blasts, pulses, texts, doors.

### To move

Speed up and down is in lines a pass, up to 7. With the key up it grows by 1 a pass. Without it, it falls by 2, to -7. On a floor he sinks into his cushion of air: the speeds from the table at 0xF7F4 to its 0x80. Under a ceiling he stops. A fall past line 146 leaves the room, and so does a rise past line 0.

Speed left and right is -31 to 31. A key adds 3 a pass, and only 1 near zero or when he brakes. Without a key it goes to zero by 1. Bits 3 and 4 plus 1 are the steps of 2 pixels in a pass. When the direction goes past its last figure he is a cell further. A wall turns the speed round at half, and starts a script of figures. A step of one cell lifts him.

The three cells of height count for a wall, and the row under them when he stands. Somebody who is in something solid goes up at 7.

After 256 passes without a key he turns round, then looks at the player.

### Shots

A shot starts at line 8 of the figure, at the cell in front of it. It flies until something solid, column 1 or column 26. It stops at the first pixel that is lit there: somebody, a star, another shot. Only one shot can be on a line. It needs 2 passes to load, or 1 with the better gun.

It is drawn for 20 passes from the table at 0xF82D + 39, two bytes further back each pass.

A hit takes 8 from the life byte: bits 3 to 7 are the energy, bits 0 to 2 the kind. With less than 8 left, he dies: a script of figures from 0xF978. A hit by the player gives 500, but not when it is one of his own side.

### The others

A soul on the player's side is not dangerous: kind 3 for Dan, kind 2 for the Mekon. Somebody in the room looks for the first of two kinds in the list, and goes to his line and column. He fires when he looks the right way. With a random number of 1 he loses interest, and then wanders left, right, or not at all.

At most three are in a room. A soul from the room to the right comes in with 3 chances in 256, one from the left with 2, and one from the room above with 2, through the top. The rest jump to a room near the player. Dan and the Mekon, when they are not the player, only come from above. The second soul gets its full energy back in each pass, so it never dies.

### Things in the rooms

| Tile | What it does |
|---|---|
| set A 0x5C | a panel. Dan shoots it: 3500, and the clock starts. The Mekon stands at it, and frees a Treen |
| set B 0x5C | the generator. A shot opens the force fields in the rooms of the list at 0xFC35 |
| 0x88, 0x8A | a button. A shot opens the door below it. The door goes up a row a pass, waits 30 passes, and comes down. It goes up again when somebody is under it |
| 0xF9, 0xDD | belts: speed -30 and 30 |
| 0xF1 | a charger: 8 energy in each pass |
| 0xFE, 0xFF | magnets, in the column beside them |
| 0x48 in row 10 | the crusher. It waits until somebody is at line 72 or lower, and 20 passes. It kills who is in its column between lines 72 and 127 |
| 0x8D 0x8E, 0x93 | guns in the wall. Each fires with 50 chances in 256 in each pass |
| 0xA9 | the card, for the last level |
| 0x82 | stops the magnets |
| 0x80 | full energy |
| 0xC0 | the better gun |
| 0x42 | the suit: Dan looks like a Treen. For the Mekon, full energy |

The key down takes what is in the row under the feet.

### Levels

The table at 0xFC04 has 8 bytes a level: the panels, five digits of the clock with the seconds first, the last room, the first room of the next level. 0xFF ends it. The clock runs from the first panel on for Dan, and from the start for the Mekon. A second of it is from 1 to 30 parts of a pass: the fewer minutes are left, the faster it runs.

When the player is in the last room at column 15 or further, and no door moves, the clock runs 50 times faster.

At zero the level is done when no panel is left, the player is there, and no door moves. The last level, in room 0xAD, also needs the card, and the suit for Dan. Anything else ends the game.

A life lost starts again in the room of the table at 0xFC25, with full energy. There are 6 lives, and one more each time the digit of ten thousands gets to 5 or 0.

## Sound

All of it is the speaker, on port 0xFE.

| What | How |
|---|---|
| the start, the last life | 256 pulses, each 16 T-states shorter than the last |
| a shot in the air | on while it is drawn, once a pass for each shot |
| the end of the time | 100 random levels of 1600 T-states, 40 times, while the colours change |
| dust | the level changes with each grain |

## Faults that stay

- After somebody woke the crusher, he fires in every pass.
- The crusher takes somebody out of the room, and he stays in the list of those who are there.
- When one of the others leaves, the next one in the list waits a pass.
- A gun close to the edge can send its shot to another line.
- The cells under the last row are the record of the player: near the bottom they are solid.

Two faults do not stay. A game that ended while the player died left the next game stuck. And whoever got into room 0x20, a page of the menu, made the original overwrite its own tables and crash.

## Bytes with no use

0x6400 to 0x64FF, which the game clears, 0x97CE to 0x97FF, and short pieces of code that nothing calls. `check.py` names them.
