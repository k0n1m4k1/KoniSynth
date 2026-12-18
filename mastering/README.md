# mastering/

Command-line tools for analysing, mixing and mastering music made with KoniSynth. They are separate from the plugin:
nothing here is built into KoniSynth or shipped in a release. All processing that colours the sound goes through
KoniSynth itself (KoniBench rendering with the mix as audio input); Python only measures, sets gain and limits peaks.

Requires the Release build of `KoniBench` and the VST3 in `build/` (or `KONIBENCH` / `KONISYNTH_VST3`), numpy and scipy.
`ffmpeg` (in `PATH` or `FFMPEG`) only to read formats other than WAV.

| File | Purpose |
|---|---|
| `audio.py` | WAV I/O; loudness (ITU-R BS.1770-4), loudness range (EBU Tech 3342), true peak (4x) |
| `analyze.py` | Report: loudness, LRA, true peak, PLR, tonal balance per octave, harshness (2.5-8 kHz), low-end mono (< 120 Hz), width per octave, energy map per section |
| `reference.py` | Builds a tonal-balance reference curve (JSON, octave levels only) from a folder of reference recordings |
| `chain.py` | Master: one stereo render through KoniSynth (EQ, tube, de-esser, compressor, transient, Bass Mono), then gain and a stereo-linked true-peak limiter |
| `melody.py` | Melody statistics (pentatonic share, semitone steps, range, repetition) and chord clashes measured in ms, accepting stepwise resolutions |
| `samples.py` | Index of a sample library by file name (genre, type, multisample instruments with their notes and velocities) and search |
| `lyrics.py` | Lyric intelligibility: transcribes a sung passage with faster-whisper and scores it against the lyrics (accuracy and word recall) |

```
python mastering/analyze.py mix.wav [--ref curve.json] [--sections "intro:0,drop:32.5"]
python mastering/reference.py <folder> curve.json
python mastering/chain.py mix.wav master.wav --target -12 [--eq "eqHighOn=1,eqHighFreq=7000,eqHighGain=-2"] [--eq auto --ref curve.json]
python mastering/samples.py index <library folder> index.tsv
python mastering/samples.py find index.tsv kick house [--type Kick] [--inst]
python mastering/lyrics.py song.wav lyrics.txt --lang es [--model small] [--start 20 --end 150] [--vad]
```

`lyrics.py` needs `faster-whisper` (not a dependency of anything else here); the first run downloads the model.

## Notes

- `chain.py` feeds the mix through the audio input in stereo (**Input Stereo**), so the dynamics are linked and keep the
  stereo image. Null test (Input Monitor, no effects): residual -127 dB per channel, 0 samples of latency. The mix enters
  12 dB down (24-bit intermediate WAV with headroom), so a compressor or de-esser threshold sees it 12 dB lower.
- On a full mix, Whisper invents words over the music: use `--start` / `--end` on a sung passage and read the recall.
  `--vad` can discard a vocoder voice entirely.
- `--eq auto` requires a reference curve. Against pink noise it cut 4 dB of lows and added 3 dB of highs on an acid
  track, and the limiter went from 5.1 to 9.0 dB of reduction: electronic music carries more low end than pink noise.
- Reference recordings stay wherever the user keeps them; only the octave levels are stored.

## Sources

- Low end in mono below ~100-120 Hz, saturate the bass rather than the sub: [Mastering The Mix](https://www.masteringthemix.com/pages/how-to-mix-low-end), [iZotope](https://www.izotope.com/en/learn/mastering-low-end).
- Harshness in 2.5-8 kHz, dynamic EQ or de-essing rather than static cuts: [iZotope](https://www.izotope.com/en/learn/6-ways-to-tame-a-bright-mix.html), [Waves](https://www.waves.com/vocal-eq-tips-f6-dyanmic-eq-tutorial).
- Bus glue compression 2:1-4:1, 2-5 dB of reduction, EQ → compression → limiter: [MusicRadar](https://www.musicradar.com/how-to/compress-mix-bus), [Envato Tuts+](https://music.tutsplus.com/how-to-master-electronic-music--cms-28982t).
- Average commercial spectrum as a mixing target: [Pestana, Ma and Reiss, AES 135](https://joshreiss.github.io/documents/2013/Pestana%20Ma%20Reiss%20-%20AES135.pdf).
