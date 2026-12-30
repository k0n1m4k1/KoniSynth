# Development ROMs

Sound ROM images for **developing and testing KoniSynth only**. They let anyone who builds the project hear and test the
kits that are silent without ROMs. They are not part of any release and KoniSynth never installs or loads them by
itself.

**These are not dumps of the original chips.** Each ROM image was rebuilt from recordings of the machine, with the layout
and encoding of the original ROM, so it only approximates the real sound. The two of the Simmons SDS-V and the Gravis
UltraSound patches are new sounds made for KoniSynth: they do not imitate the originals. Do not use any of them to judge
how faithful a machine is.

| Folder | Machine | Images | Made with |
|---|---|---|---|
| `DMX` | Oberheim DMX (1981) | 15 of 4 KiB | `tools/make_dmx_rom.py` |
| `SDS-V` | Simmons SDS-V (1981), hi-hat and cymbal | 2 of 4 KiB | `tools/make_sdsv_rom.py` |
| `TR-707` | Roland TR-707 (1985) | 4 of 32 KiB | `tools/make_707_rom.py` |
| `TR-727` | Roland TR-727 (1985) | 4 of 32 KiB | `tools/make_727_rom.py` |
| `TR-909` | Roland TR-909 (1983), hi-hats and cymbals | 3 of 32 KiB | `tools/make_909_rom.py` |
| `GUS` | Gravis UltraSound | 32 patches and `timidity.cfg` | `tools/make_gus_patches.py` |

`RECONSTRUCTED.txt` in each folder of rebuilt ROMs lists the recordings used and the SHA-1 of every image. The one of
the TR-909 also quotes the terms of its recordings (Rob Roy Recordings, 1995): free to copy and distribute, not for
profit.

## How to use them

- In KoniSynth: choose the kit in the Drum Machine engine, press **Locate...** in the side panel and choose its folder
  here. For the patches, choose the Gravis UltraSound engine and pick the `GUS` folder in its patch menu.
- In the tests and in KoniBench: set `KONI_DMX_ROMS`, `KONI_SDSV_ROMS`, `KONI_TR707_ROMS`, `KONI_TR727_ROMS`,
  `KONI_TR909_ROMS` or `KONI_GUS_PATCHES` to the folder. The automatic tests do not need any of these files: they
  write their own.

The program ROMs of the TR-707 and TR-727, which hold their factory patterns, are not here. Without them the pattern
memory starts empty.
