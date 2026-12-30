---
name: separate-stems
description: Split a finished recording into drums, bass, other and vocals, to study its balance or to take a voice for a remix. Use when the original stems do not exist.
---
<!-- KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt) -->

# Separate a recording into stems

```
python mastering separate song.wav --out stems [--start 30 --end 60]
```

- With the project's own stems, use those: separation is an estimate (drums within 0.9 LU, bass 0.1 to 2.8 LU in our tests).
- For the lead vocal only: `python mastering voice song.wav voice.wav`. It also removes backing vocals at the sides, reverb and noise.
  If it clips words, `--centre soft --noise 6`. Then `python mastering slice voice.wav phrases --words --longest 15` cuts it into phrases
  without splitting words.
- Listen to the voice alone before building on it. Reverb and backing vocals stay with it. Synthetic voices can end up in `other`.
- Clean a noisy speaking voice with `python mastering restore denoise vocals.wav clean.wav`. Not for music: it removes what is not voice.
- `restore sr` rebuilds highs in old or narrow recordings. They are invented, so do not measure or calibrate against them.
- Next: [make-samples](../make-samples/SKILL.md).

Separating someone else's recording does not give rights over it. Keep it private unless the user has permission.
