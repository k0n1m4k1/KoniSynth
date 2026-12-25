---
name: make-samples
description: Cut a voice, a melody or a drum loop into clean samples, optionally fitted to a new tempo. Use for vocal chops, one-shots and sliced loops.
---
<!-- KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt) -->

# Make samples from a recording

| Material | Order |
|---|---|
| Voice or melody | `python mastering slice vocals.wav pieces` (one per phrase, `--gap .2` splits more) |
| Drum loop | `python mastering slice loop.wav hits --mode hits` |
| Known moments | `python mastering slice vocals.wav hook --at "hook:12.3-14.5,yeah:20-20.6"` |
| Another tempo | add `--from-bpm 104 --bpm 122` (same pitch, keep it within about ±20 %) |

1. For a voice, find the words first: `python mastering lyrics vocals.wav --lang en` gives their times.
2. Cut whole phrases or whole words. The limits move to the quietest point within 70 ms. `--exact` turns that off.
3. Listen to each piece: no click at the start, no cut consonant, no next word at the end.
4. `slices.json` keeps the original times. To place a phrase, put its **stressed syllable** on the beat, not the start of the file.

To search an existing library: `python mastering samples index <folder> index.tsv`, then `samples find index.tsv kick house`.
Next: [combine-samples](../combine-samples/SKILL.md).
