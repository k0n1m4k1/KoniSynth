---
name: write-arrangement
description: Write or develop a song as a multitrack MIDI file from a text score, check it and render it with KoniSynth presets. Use to compose an arrangement, or new parts for an existing one.
---
<!-- KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt) -->

# Write an arrangement

1. Decide before writing notes: tempo, key and mode, form with bar numbers, the chord of each bar, and the role of each part (pulse, bass, harmony, main line, answer, colour).
2. Write the score (format at the top of `create/score.py`):

```json
{"bpm": 118, "chords": [[1, "D3+F3+A3"], [3, "Bb2+D3+F3"]],
 "tracks": [
  {"name": "bass", "preset": "Mono Bass 101", "lines": [
    {"bar": 1, "notes": "D2:1.5 D2:.5 A2:1 F2:1 |", "repeat": 2},
    {"bar": 3, "notes": "Bb1:1.5 Bb1:.5 F2:1 D2:1 |", "repeat": 2}]},
  {"name": "lead", "preset": "Fat Mono Lead", "lines": [{"bar": 5, "notes": "-:1 A4:1 Bb4:.5 A4:.5 F4:1 |", "velocity": 96}]}]}
```

3. `python mastering score song.json song.mid`. A bar that does not add up stops it. It also lists long notes that clash with the chord: keep one only on purpose.
4. Render each part with `render_stems` of the MCP bridge (the `tracks` list is printed ready to paste, with exact preset names), or with the MIDI player's stems dialog.
5. Join the WAV files with [combine-samples](../combine-samples/SKILL.md).

Good practice:
- One main line at a time. The others answer in its rests.
- Something changes every 8 bars: a part enters or leaves, the register, the rhythm or the harmony. Repeating a block unchanged is not development.
- Keep bass and kick from hiding each other, and leave the low octave to one of them.
- Take the language of a style (rhythm, instruments, energy), never someone's melody.
