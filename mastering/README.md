<!-- KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt) -->

# mastering/

Command-line tools for analysing, mixing and mastering music made with KoniSynth. They are separate from the plugin:
nothing here is built into KoniSynth or shipped in a release. All processing that colours the sound goes through
KoniSynth itself (KoniBench rendering with the mix as audio input). Python only measures, sets gain and limits peaks.

Start with `python mastering check`: it lists what can be used on this computer and what is missing. `python mastering setup`
installs the Python packages and downloads AI models, after showing what, how much and under which licence, and asking.

| Folder | Tool | Purpose |
|---|---|---|
| `core/` | `check` | What can be used on this computer, what is missing and how to get it |
| | `setup` | Installs [requirements.txt](requirements.txt) and downloads the models of [models.json](models.json), with their checksums |
| | `devices` | Devices found for the AI models |
| `analysis/` | `analyze` | Loudness, LRA, true peak, PLR, tonal balance per octave, harshness (2.5-8 kHz), low-end mono (< 120 Hz), width, energy map per section |
| | `reference` | Tonal-balance curve (JSON, octave levels only) of a folder of reference recordings |
| | `lyrics` | Transcribes a sung passage and scores it against the lyrics. `--engine audacity` uses Audacity's Whisper, `--voice` isolates the vocals first |
| `process/` | `separate` | Splits a mix into drums, bass, other and vocals (HTDemucs v4) and measures the balance. With two files, compares yours with a reference |
| | `voice` | Lead vocal of a song, alone and dry: `separate`, centre of the stereo image, dereverberation (WPE) and `restore denoise` |
| | `restore` | `sr`: rebuilds missing highs (AudioSR). `denoise`: removes noise from a voice (`--model` deepfilternet3, deepfilternet2 or denseunet) |
| | `chain` | Master: KoniSynth effects (EQ, tube, de-esser, compressor, transient, Bass Mono), in stages if needed, then gain and a stereo-linked true-peak limiter |
| `create/` | `samples` | Index of a sample library by file name, and search |
| | `slice` | Cuts a recording into samples by phrases, hits or times, and fits them to another tempo. `--words` never cuts inside a word |
| | `mix` | Places samples and stems on a timeline, with level, pan, fades and ducking |
| | `score` | Writes a MIDI file from a text score, checking bar lengths, melodies and clashes |
| | `musicgen` | Sketch from a text prompt, or the continuation of a recording (MusicGen small) |
| `release/` | `album` | Gapless album tracks, CD image with cue sheet, and singles |
| `skills/` | - | [One guide per task](skills/README.md), for people and for AI agents |
| `tests/` | - | `python mastering/tests/test_tools.py` |

`core/` also has `audio.py` (WAV I/O, ITU-R BS.1770-4 loudness, EBU Tech 3342 range, 4x true peak), `ov.py` (OpenVINO models) and `paths.py`, the only
file that knows where things are. `analysis/melody.py` measures melodies and is used by `score` and the bridge.

```
python mastering                                     (list of tools, and python mastering <tool> --help for its options)
python mastering setup [--models htdemucs_v4,deepfilternet3] [--dry-run]
python mastering analyze mix.wav [--ref curve.json] [--sections "intro:0,drop:32.5"]
python mastering reference <folder> curve.json
python mastering lyrics song.wav lyrics.txt --lang es [--start 20 --end 150] [--voice] [--engine audacity]
python mastering separate reference.wav [mine.wav] [--out folder] [--start 30 --end 60]
python mastering voice song.wav voice.wav [--centre soft] [--noise 6] [--isolated]
python mastering restore sr old.wav restored.wav [--cutoff 6000] [--steps 50] [--speech]
python mastering restore denoise voice.wav clean.wav [--limit 20] [--model deepfilternet2]
python mastering chain mix.wav master.wav --target -12 [--eq "eqHighOn=1,eqHighFreq=7000,eqHighGain=-2"] [--eq auto --ref curve.json]
python mastering chain mix.wav master.wav --stage "eqLowCut=30" --stage "compThreshold=-24,compRatio=2" --stage "tubeDrive=3"
python mastering samples index <library folder> index.tsv
python mastering samples find index.tsv kick house [--type Kick] [--inst]
python mastering slice voice.wav pieces [--mode phrases|hits] [--at "hook:12.3-14.5"] [--from-bpm 104 --bpm 122]
python mastering slice voice.wav pieces --words [--lang es] [--longest 15]
python mastering mix plan.json mix.wav
python mastering score score.json song.mid
python mastering musicgen "dark cinematic strings, 70 bpm" sketch.wav [--seconds 15] [--seed 1] [--mono] [--continue audio.wav]
python mastering album album.json <new folder> [--singles] [--no-cd]
```

What each tool needs (packages, external programs, models and their licences) is listed in [REQUIREMENTS.md](REQUIREMENTS.md).

An AI agent can use all of them through the [MCP bridge](../Agent/KoniSynth-mcp/README.md#mixing-and-mastering).

## Notes

- `chain` feeds the mix through the audio input in stereo (**Input Stereo**), so the dynamics are linked and keep the
  stereo image. Null test (Input Monitor, no effects): residual -127 dB per channel, 0 samples of latency. The mix enters
  12 dB down (24-bit intermediate WAV with headroom), so a compressor or de-esser threshold sees it 12 dB lower.
- Inside one pass KoniSynth's order is fixed: tube, EQ, transient, de-esser, compressor. `--stage` runs one pass per stage, for any other order.
- `slice` stretches with ffmpeg's `rubberband` and `transients=mixed`. With its default setting a sustained tone came out 27 to 50 cents off.
- On a full mix, Whisper invents words over the music: use `--start` / `--end` on a sung passage and read the recall.
  `--vad` can discard a vocoder voice entirely.
- Isolating the vocals helps the transcription. On 70 s of a clear English vocal, against automatic captions: `base` found
  82 % of the words in the mix and 90 % in the isolated voice.
- Voice denoising, 14 s of synthetic speech with added noise (measured below 7 kHz): the signal-to-noise ratio rose from 10.8 to 13.4 dB
  with `deepfilternet3`, 13.6 with `deepfilternet2` and 11.6 with `denseunet`. The noise left in the pauses dropped 22, 30 and
  31 dB. No delay in any of them. `denseunet` works at 16 kHz, so its output has nothing above 8 kHz.
- `voice` trades dryness against whole words. On a pop song with backing vocals (254 words), the defaults left cuts of 40 ms or more in 64
  words and the chorus vocals at -55 dB. `--centre soft --noise 6` left them in 24 words, with the chorus at -21 dB and more reverb.
  Backing vocals in the centre stay.
- `small.en-tdrz` marks where the speaker changes. It did in the Apollo 13 radio exchange (English), and did not with two synthetic voices.
- Separation is an estimate. Against three of our own mixes with known stems, the drum level was within 0.9 LU and the bass
  within 0.1 LU in two (2.8 LU in the third). Synthetic voices can end up in `other`. For your own music use the real stems.
- The highs added by `restore sr` are invented by the model, and came out 4-7 dB louder than the original between 5 and
  12 kHz in one test. Good for listening, not for measuring or calibrating a sound. Below the cutoff the source is untouched.
- `--eq auto` requires a reference curve. Against pink noise it cut 4 dB of lows and added 3 dB of highs on an acid
  track, and the limiter went from 5.1 to 9.0 dB of reduction: electronic music carries more low end than pink noise.
- Reference recordings stay wherever the user keeps them. Only the octave levels are stored.

## Sources

- Low end in mono below ~100-120 Hz, saturate the bass rather than the sub: [Mastering The Mix](https://www.masteringthemix.com/pages/how-to-mix-low-end), [iZotope](https://www.izotope.com/en/learn/mastering-low-end).
- Harshness in 2.5-8 kHz, dynamic EQ or de-essing rather than static cuts: [iZotope](https://www.izotope.com/en/learn/6-ways-to-tame-a-bright-mix.html), [Waves](https://www.waves.com/vocal-eq-tips-f6-dyanmic-eq-tutorial).
- Bus glue compression 2:1-4:1, 2-5 dB of reduction, EQ → compression → limiter: [MusicRadar](https://www.musicradar.com/how-to/compress-mix-bus), [Envato Tuts+](https://music.tutsplus.com/how-to-master-electronic-music--cms-28982t).
- Average commercial spectrum as a mixing target: [Pestana, Ma and Reiss, AES 135](https://joshreiss.github.io/documents/2013/Pestana%20Ma%20Reiss%20-%20AES135.pdf).
