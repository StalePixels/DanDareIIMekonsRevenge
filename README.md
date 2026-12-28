# Dan Dare II - Mekons' Revenge Enhancer

A mod for the ZX Spectrum Next of the Spectrum game Dan Dare II - Mekons' Revenge, by Andy Green and Martin Wheeler for Virgin Games, with 256-colour pictures, hardware sprites and smooth motion. The game plays as the original does. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/guns.png" width="256" height="192" alt="Dan and two jet pack troopers in the room with the wall guns"> <img src="docs/screenshots/treens.png" width="256" height="192" alt="Dan and two Treens beside a super Treen in its tank"> <img src="docs/screenshots/title.png" width="256" height="192" alt="The menu with the Mekon's ship and Dan's face">

## Get the game

The game is on SPUN, the Next's package manager: [Dan Dare II Enhancer](https://spun.nextbestnetwork.com/catalogue/ui9b0n). On a Next with SPUN:

```
.spun get ui9b0n
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/ui9b0n/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/dan_dare_ii](https://www.stalepixels.com/dev/spooge/dan_dare_ii/).

## Start it

Open `DanDareIIMekonsRevenge.nex` in the NextZXOS Browser. The first run downloads the original disk image through the Next's WiFi and saves it as `Dan Dare II - Mekon's Revenge.dsk`, beside the NEX. Later runs need no network. You can also put the file there yourself: 214784 bytes, with CRC32 `AD23D8BD`. The program checks its size and its CRC32 at each start, and never writes over a file that is on the card.

## The game

In the menu, S starts a game. Then 1 is Dan Dare and 2 is the Mekon.

As Dan, destroy every panel of a level. The first one starts the clock. Be at the way out when the time ends.

As the Mekon, the clock runs from the start. Stop in front of a panel to set a super Treen free.

A shot at the button above a door opens it. The flashing machines in the wall fill up your energy.

## Controls

D in the menu chooses one of these. The game starts with 2.

| | Up | Down | Left | Right | Fire |
|---|---|---|---|---|---|
| 1 Keyboard | Q | A | I | O | P |
| 2 Sinclair joystick | 9 | 8 | 6 | 7 | 0 |
| 3 Kempston joystick | up | down | left | right | fire |
| 4 Cursor keys | 7 | 6 | 5 | 8 | 0 |

Down also takes a thing that lies under you. CAPS SHIFT holds the game, and again to go on. ENTER and L together end it.

## Build

You need Docker, with the image `z88dk/z88dk:latest`, git and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

`make` builds `build/debug/DanDareIIMekonsRevenge.nex` and `make release` builds `build/release/DanDareIIMekonsRevenge.nex`. The build does not need the original disk image. The tools for the pictures do, in `original/`, and they need Pillow. `AGENTS.md` says how the program works, and `docs/map.md` what is in the original.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
