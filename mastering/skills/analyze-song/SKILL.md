---
name: analyze-song
description: Measure a finished song or a mix and say what to change, optionally against a reference. Use for loudness, tonal balance, width, structure or "why does mine sound worse".
---
<!-- KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt) -->

# Analyze a song

1. `python mastering analyze song.wav --sections "intro:0,verse:16,drop:48"` (times in seconds, leave `--sections` out if unknown).
2. With references the user owns: `python mastering reference <folder> curve.json`, then `analyze ... --ref curve.json`. Use the same style: pink noise is not a target.
3. For the balance between parts, `python mastering separate reference.wav mine.wav` compares drums, bass, other and vocals in LU.

Read the numbers in this order:

| Look at | Acts on |
|---|---|
| True peak above -1 dBTP | the limiter ceiling |
| 20-60 Hz weight, 60-250 Hz punch | kick and bass levels, low cut |
| 250 Hz-2 kHz body, 2-6 kHz presence, 2.5-8 kHz harshness | EQ, or de-esser if it is only at moments |
| 6-12 kHz definition, above 12 kHz air | hats, reverb, high shelf |
| Low end not mono below 120 Hz | Bass Mono |
| Flat energy map | the arrangement, not the master |

Fix a part in the mix before correcting the whole song in the master. Report differences in dB with the band, and separate what was measured from
what is a matter of taste: the listener decides.
