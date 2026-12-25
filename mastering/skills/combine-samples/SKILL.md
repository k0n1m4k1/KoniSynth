---
name: combine-samples
description: Place samples, loops and rendered stems on a timeline and add them into one mix, with levels, pan, fades and sidechain ducking. Use to assemble a beat, a remix or a stem mix.
---
<!-- KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt) -->

# Combine samples and stems

```
python mastering mix plan.json mix.wav
```

```json
{"bpm": 122, "tracks": [
  {"name": "kick",  "file": "kick.wav", "beats": [0, 1, 2, 3], "every": 4, "times": 32, "gain": -8},
  {"name": "hook",  "file": "pieces/hook.wav", "beats": [32, 64], "gain": -11, "fade_out": 0.2},
  {"name": "bass",  "file": "stems/bass.wav", "at": [0], "gain": -12, "duck": {"by": "kick", "db": 5, "release": 0.12}}]}
```

- `beats` count from 0, so bar `n` starts at `4 * (n - 1)` in 4/4. `at` is in seconds. All the options are at the top of `create/mix.py`.
- Set levels from the most important part down, and leave room: around -18 LUFS and peaks under -6 dBFS before mastering.
- The table it prints has the LUFS of each track. A part that never plays with anything else is easier to judge alone.
- Two samples in the same octave at the same time compete: move one, transpose it or duck it. Check that pitched samples are in the key of the song.
- One voice phrase needs space around it. Repeat a short piece, not the whole line, when it is used as rhythm.
- It does not colour the sound. Reverb, delay and filters belong in KoniSynth, before this step.
