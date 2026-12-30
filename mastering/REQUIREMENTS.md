<!-- KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt) -->

# Requirements of mastering/

Everything the tools in this folder need. Nothing here is a dependency of the plugin, and no model, recording or
third-party binary is included in the repository. Versions are the ones the tools were tested with on Windows 11.

`python mastering check` checks this list on your computer and says what is missing. `python mastering setup` gets the packages and the
models, after asking. It does not install programs.

## What each tool uses

| Tool | Python packages | Programs | Models |
|---|---|---|---|
| `analyze`, `reference` | numpy, scipy | ffmpeg (only for formats other than WAV) | - |
| `slice` | numpy, scipy | ffmpeg with the `rubberband` filter (only to change the tempo) | - |
| `slice --words` | numpy, scipy, faster-whisper | - | Whisper small (CTranslate2) |
| `mix`, `album` | numpy, scipy | ffmpeg (as in `analyze`) | - |
| `score` | numpy | - | - |
| `chain` | numpy, scipy | KoniBench, KoniSynth VST3 | - |
| `check`, `setup` | - | - | - |
| `samples` | - | - | - |
| `lyrics` | numpy, scipy, faster-whisper | ffmpeg (same) | Whisper (CTranslate2) |
| `lyrics --engine audacity` | numpy, scipy | Audacity | Whisper (ggml + OpenVINO encoder) |
| `lyrics --voice`, `separate` | numpy, scipy | Audacity | HTDemucs v4 |
| `voice` | numpy, scipy | Audacity | HTDemucs v4 (not with `--isolated`), DeepFilterNet3 (not with `--noise 0`) |
| `restore sr` | numpy, scipy | Audacity | AudioSR |
| `restore denoise` | numpy, scipy | Audacity | DeepFilterNet3, DeepFilterNet2 or DenseUNet |
| `musicgen` | numpy, scipy | Audacity | MusicGen small |

## Python packages

Python 3.14. Listed in [requirements.txt](requirements.txt).

| Package | Tested | Needed for |
|---|---|---|
| numpy | 2.5.5 | everything except `samples` |
| scipy | 1.18.1 | filters, resampling, spectra |
| faster-whisper | 1.2.1 (ctranslate2 4.9.4) | `lyrics` with its default engine, and `slice --words` |

## Programs

| Program | Tested | How it is found |
|---|---|---|
| KoniBench and the KoniSynth VST3 | Release build | newest Release build in `build*/`, or `KONIBENCH` and `KONISYNTH_VST3` |
| ffmpeg | N-121186 (2025-09) | `PATH`, or `FFMPEG` |
| Audacity with the OpenVINO AI effects | 3.7.9 | Windows registry, or `AUDACITY_DIR` |

The AI tools (`ov.py` and those that import it) run on **Windows only**. They do not start Audacity: they load two of its
libraries and read its models in place, without changing anything in its folder.

## APIs

| API | Library | Used by |
|---|---|---|
| OpenVINO C API | `openvino_c.dll`, shipped with Audacity | `core/ov.py`, through `ctypes` |
| whisper.cpp C API | `whisper.dll`, shipped with Audacity | `lyrics --engine audacity`, through `ctypes` |

No online service or API key is used. faster-whisper downloads its model from Hugging Face the first time.

The layout of the whisper.cpp parameters changes between versions. `lyrics` checks it and stops if it does not match.

## Models

Audacity's OpenVINO effects install them in its `openvino-models` folder, and the tools read them there. `python mastering setup --models <name>`
downloads any that are missing to `mastering/models/` (or `KONI_MODELS`), which is searched first and is not in the repository. The addresses, sizes and
SHA-256 of every file are in [models.json](models.json): the same files as the installer of those effects.

| Model | Files | Size | Licence of the weights |
|---|---|---|---|
| HTDemucs v4 | `htdemucs_v4` | 99 MB | MIT |
| Whisper | `ggml-<model>.bin`, `ggml-<model>-encoder-openvino` | 0.6 GB (small) | MIT |
| Whisper small.en-tdrz (tinydiarize) | `ggml-small.en-tdrz.bin`, `ggml-small.en-tdrz-encoder-openvino` | 0.7 GB | MIT |
| AudioSR | `audiosr/` | 2.0 GB | MIT |
| DeepFilterNet3 | `deepfilternet3/` | 9 MB | MIT |
| DeepFilterNet2 | `deepfilternet2/` | 10 MB | MIT |
| DenseUNet | `noise-suppression-denseunet-ll-0001` | 9 MB | Apache-2.0 |
| MusicGen small, mono and stereo | `musicgen/` | 2.8 GB | **CC BY-NC 4.0: non-commercial use only** |

Licences as declared in Intel's model repositories on Hugging Face. Because of the MusicGen licence, its output is meant
as private reference material, not as part of a release.

## Speed and devices

Measured on an Intel Core Ultra 9 288V with Arc 140V graphics (driver 32.0.101.9261). `ov.py` caches the compiled GPU
models in the temporary folder (`KONI_OV_CACHE` to change it), so the first run is slower.

| Tool | Device | Time |
|---|---|---|
| `separate` | GPU / CPU | 10.5 s / 15.3 s for 30 s of audio, loading included |
| `restore sr` | GPU | 3.5 s for 10.24 s of mono audio and 20 steps, plus 27 s of loading the first time |
| `restore denoise` | CPU | 0.9 s for 40 s of mono audio, and with `deepfilternet2` 0.4 s for 14 s |
| `restore denoise --model denseunet` | CPU | 11.9 s for 14 s of mono audio |
| `musicgen` | CPU | 35 s for 5 s of stereo audio |
| `lyrics --engine audacity`, `base` | CPU | 12 s for 70 s of audio |
| `lyrics --engine audacity`, `small` | CPU | 68 s for the same passage |
| `lyrics`, `small` (faster-whisper) | CPU | 9 s for the same passage |

Known problem: Audacity's Whisper `small` hangs on this GPU, so that engine always runs on the CPU. Up to `small`,
faster-whisper is the better choice.

## Credits

The processing around each model follows Intel's [openvino-plugins-ai-audacity](https://github.com/intel/openvino-plugins-ai-audacity)
(GPL-3.0) and the original projects: [Demucs](https://github.com/facebookresearch/demucs),
[AudioSR](https://github.com/haoheliu/versatile_audio_super_resolution), [DeepFilterNet](https://github.com/Rikorose/DeepFilterNet),
[AudioCraft](https://github.com/facebookresearch/audiocraft) and [whisper.cpp](https://github.com/ggml-org/whisper.cpp).
