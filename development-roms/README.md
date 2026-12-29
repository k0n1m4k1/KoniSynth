# Development ROMs

Sound ROM images for **developing and testing KoniSynth only**. They let anyone who builds the project hear and test the
kits that are silent without ROMs. They are not part of any release and KoniSynth never installs or loads them by
itself.

**These are not dumps of the original chips.** Each image was rebuilt from recordings of the machine, with the layout and
encoding of the original ROM, so it only approximates the real sound. Do not use them to judge how faithful a kit is.

| Folder | Machine | Images | Made with |
|---|---|---|---|
| `DMX` | Oberheim DMX (1981) | 15 of 4 KiB | `tools/make_dmx_rom.py` |
| `TR-707` | Roland TR-707 (1985) | 4 of 32 KiB | `tools/make_707_rom.py` |
| `TR-727` | Roland TR-727 (1985) | 4 of 32 KiB | `tools/make_727_rom.py` |

`RECONSTRUCTED.txt` in each folder lists the recordings used and the SHA-1 of every image.

## How to use them

- In KoniSynth: choose the kit in the Drum Machine engine, press **Locate...** in the side panel and choose its folder
  here.
- In the tests and in KoniBench: set `KONI_DMX_ROMS` to the `DMX` folder. The automatic tests do not need any of these
  images: they write their own.

The program ROMs of the TR-707 and TR-727, which hold their factory patterns, are not here. Without them the pattern
memory starts empty.
