---
name: process-chain
description: Apply EQ, compression, saturation and limiting to a mix in a chosen order and measure what each stage does. Use to master a song.
---
<!-- KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt) -->

# Processing chain: EQ, compressor, saturation, limiter

```
python mastering chain mix.wav master.wav --target -12 --ceil -1.2 \
  --stage "eqLowCut=30,eqMid1On=1,eqMid1Freq=300,eqMid1Gain=-1.5" \
  --stage "compThreshold=-26,compRatio=2,compAttack=30,compRelease=150" \
  --stage "tubeDrive=3"
```

1. **EQ first**: remove below 30 Hz, then soften what stands out. Moves of 1 to 3 dB. More than that is a mix problem.
2. **Compressor**: ratio 1.5 to 2, slow attack to keep the punch. Adjust the threshold until loud moments drop **1 to 2 dB**: each stage prints that figure.
3. **Saturation**: little, for density. Skip it if the song is already distorted.
4. **Limiter**: always last, included. Only now raise the volume, with `--target`. If it reduces more than about 3 dB, lower the target or go back to the mix.

- Thresholds see the mix 12 dB lower than the file. Parameter names are KoniSynth's (`eq...`, `comp...`, `tube...`, `deess...`, `trans...`, `monoBass`).
- Harsh only at moments: a de-esser stage (`deess...`), not a fixed cut.
- Every stage is optional. Compare with the original **at the same loudness**, because louder always seems better, and keep the one without it if there is no gain.
- Finish with `python mastering analyze master.wav`: true peak at or under -1 dBTP, and the tonal balance still where it was wanted.
