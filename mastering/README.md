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
| `lyrics.py` | Lyric intelligibility: transcribes a sung passage with faster-whisper and scores it against the lyrics (accuracy and word recall). `--engine audacity` uses Audacity's Whisper instead, `--voice` isolates the vocals first |
| `separate.py` | Splits a mix into drums, bass, other and vocals (HTDemucs v4) and measures the balance; with two files, compares yours with a reference |
| `restore.py` | `sr`: rebuilds the missing highs of a band-limited recording (AudioSR). `denoise`: removes background noise from a voice (DeepFilterNet3) |
| `musicgen.py` | Sketches from a text prompt, or the continuation of a recording (MusicGen small) |
| `ov.py` | Runs the OpenVINO models shipped with Audacity from Python (used by the four above); on its own, lists the devices found |

```
python mastering/analyze.py mix.wav [--ref curve.json] [--sections "intro:0,drop:32.5"]
python mastering/reference.py <folder> curve.json
python mastering/chain.py mix.wav master.wav --target -12 [--eq "eqHighOn=1,eqHighFreq=7000,eqHighGain=-2"] [--eq auto --ref curve.json]
python mastering/samples.py index <library folder> index.tsv
python mastering/samples.py find index.tsv kick house [--type Kick] [--inst]
python mastering/lyrics.py song.wav lyrics.txt --lang es [--model small] [--start 20 --end 150] [--vad] [--voice] [--engine audacity]
python mastering/separate.py reference.wav [mine.wav] [--out folder] [--start 30 --end 60]
python mastering/restore.py sr old.wav restored.wav [--cutoff 6000] [--steps 50] [--speech]
python mastering/restore.py denoise voice.wav clean.wav [--limit 20]
python mastering/musicgen.py "dark cinematic strings, 70 bpm" sketch.wav [--seconds 15] [--seed 1] [--mono] [--continue audio.wav]
```

What each tool needs (packages, external programs, models and their licences) is listed in [REQUIREMENTS.md](REQUIREMENTS.md).

## Notes

- `chain.py` feeds the mix through the audio input in stereo (**Input Stereo**), so the dynamics are linked and keep the
  stereo image. Null test (Input Monitor, no effects): residual -127 dB per channel, 0 samples of latency. The mix enters
  12 dB down (24-bit intermediate WAV with headroom), so a compressor or de-esser threshold sees it 12 dB lower.
- On a full mix, Whisper invents words over the music: use `--start` / `--end` on a sung passage and read the recall.
  `--vad` can discard a vocoder voice entirely.
- Isolating the vocals helps the transcription. On 70 s of a clear English vocal, against automatic captions: `base` found
  82 % of the words in the mix and 90 % in the isolated voice.
- Separation is an estimate. Against three of our own mixes with known stems, the drum level was within 0.9 LU and the bass
  within 0.1 LU in two (2.8 LU in the third); synthetic voices can end up in `other`. For your own music use the real stems.
- The highs added by `restore.py sr` are invented by the model, and came out 4-7 dB louder than the original between 5 and
  12 kHz in one test. Good for listening, not for measuring or calibrating a sound. Below the cutoff the source is untouched.
- `--eq auto` requires a reference curve. Against pink noise it cut 4 dB of lows and added 3 dB of highs on an acid
  track, and the limiter went from 5.1 to 9.0 dB of reduction: electronic music carries more low end than pink noise.
- Reference recordings stay wherever the user keeps them; only the octave levels are stored.

## Sources

- Low end in mono below ~100-120 Hz, saturate the bass rather than the sub: [Mastering The Mix](https://www.masteringthemix.com/pages/how-to-mix-low-end), [iZotope](https://www.izotope.com/en/learn/mastering-low-end).
- Harshness in 2.5-8 kHz, dynamic EQ or de-essing rather than static cuts: [iZotope](https://www.izotope.com/en/learn/6-ways-to-tame-a-bright-mix.html), [Waves](https://www.waves.com/vocal-eq-tips-f6-dyanmic-eq-tutorial).
- Bus glue compression 2:1-4:1, 2-5 dB of reduction, EQ → compression → limiter: [MusicRadar](https://www.musicradar.com/how-to/compress-mix-bus), [Envato Tuts+](https://music.tutsplus.com/how-to-master-electronic-music--cms-28982t).
- Average commercial spectrum as a mixing target: [Pestana, Ma and Reiss, AES 135](https://joshreiss.github.io/documents/2013/Pestana%20Ma%20Reiss%20-%20AES135.pdf).
