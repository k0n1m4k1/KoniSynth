---
name: make-cd
description: Make a CD image, one WAV at 44.1 kHz and 16 bits plus its cue sheet, from an album. Use to burn or press a CD, or to archive an album as a single file.
---
<!-- KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt) -->

# Make a CD with its cue sheet

`python mastering album album.json out/album_A` already writes it, in `CD/`: `<title>.wav` and `<title>.cue` (`--no-cd` leaves it out).

- 44.1 kHz, 16 bits, stereo, triangular dither, applied once from the 48 kHz float mix. Do not convert again.
- Track marks fall on CD frames (1/75 s), so an album without gaps plays without clicks.
- It warns above 79.8 minutes, the practical limit of an 80-minute disc. Up to 99 tracks, 4 s each at least.
- The cue sheet has titles, performer and songwriter (CD-Text). Characters outside Western European are replaced: check the names in the `.cue`.
- The WAV and the cue must stay in the same folder with those names.

Check before burning: open the `.cue` in a player, jump to each track and listen to the first second. The true peak it prints must stay under 0 dBTP.
A pressing plant may ask for DDP and ISRC codes: this tool does not write them.
