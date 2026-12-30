# KoniSynth-mcp

MCP server (stdio) that lets an agent such as Claude control KoniSynth: read and set parameters, browse, load and
save presets, render MIDI files, and mix and master the result. It talks to KoniSynth's local control server
(`Source/Agent/AgentServer.h`).

## Requirements

- KoniSynth 0.6+ with **Agent control** enabled: right-click the *KoniSynth* title (or *Options* in the standalone)
  > *Agent control (localhost)*. It is off by default; while off, KoniSynth opens no port.
- Python 3.10+ (tested with 3.14.3; on Debian/Ubuntu also the `python3-venv` package), the official MCP SDK (`mcp`, MIT)
  and `numpy` (BSD-3-Clause), pinned in `requirements.txt`.

## Setup

KoniSynth keeps the bridge in one folder of your user profile:

| System | Bridge folder |
|---|---|
| Windows | `%APPDATA%\KoniSynth\KoniSynth-mcp` |
| Linux | `~/.config/KoniSynth/KoniSynth-mcp` |

Everything below is in KoniSynth's *Agent (MCP)...* dialog: click the **MCP** LED in the top bar (next to AVX2; lit while
Agent control is on), or use Options / right-click the title. It shows which bridge it found and whether its Python
environment is ready.

### 1. Get the bridge (once), in one of two ways

- **Download it automatically:** click *Copy install command* and paste it in a terminal (cmd, PowerShell or bash). It is
  a single Python line that downloads this folder from the release tag of your KoniSynth version (for example
  `v1.1.1`) to the bridge folder, creates its Python environment (`.venv`), installs `requirements.txt` and writes the
  version to `version.txt`. KoniSynth itself never connects to the internet: the command you run does.
- **Copy it:** copy the `KoniSynth-mcp` folder of the release zip (the same version as your KoniSynth) into the bridge
  folder above, for example to use it offline. KoniSynth detects it there. Then run *Copy install command* as well: with
  the bridge already in place it downloads nothing and only creates the Python environment.

If you run KoniSynth from the unzipped release folder, the `KoniSynth-mcp` folder next to it is found too. For a bridge in
any other folder, use *Locate bridge...*.

### 2. Register it in your agent (once)

*Register in agent...* copies, with the paths of your machine:

- **Claude Code** or **Codex CLI:** a command; paste it in a terminal.
- **Other MCP clients** (Claude Desktop, Cursor, VS Code...): a JSON entry for their `mcpServers` configuration.

By hand, with `<dir>` the bridge folder:

```
claude mcp add KoniSynth --scope user -- "<dir>\.venv\Scripts\python.exe" "<dir>\konisynth_mcp.py"     # Claude Code, Windows
claude mcp add KoniSynth --scope user -- "<dir>/.venv/bin/python" "<dir>/konisynth_mcp.py"               # Claude Code, Linux
codex mcp add KoniSynth -- "<dir>\.venv\Scripts\python.exe" "<dir>\konisynth_mcp.py"                     # Codex CLI, Windows
```

```json
{ "mcpServers": { "KoniSynth": { "command": "<dir>\\.venv\\Scripts\\python.exe", "args": ["<dir>\\konisynth_mcp.py"] } } }
```

The environment by hand, if you prefer it to the install command:

```
cd <dir>
python -m venv .venv
.venv\Scripts\python -m pip install -r requirements.txt     # Windows (Linux: .venv/bin/python)
```

### 3. Every time

Turn *Agent control* on in the dialog and ask your agent to connect: the agent starts the bridge itself.

### After updating KoniSynth

Get the bridge of the new version: run *Copy install command* again (the dialog warns when the downloaded bridge is from
another version and the command then downloads the new one), or copy the new `KoniSynth-mcp` folder over the old one. The
registration in your agent stays valid: the paths do not change.

## Tools

| Tool | What it does |
|---|---|
| `status` | Engine, preset and unsaved-changes flag, plus the clock: sample rate, block, latency, host tempo/position when the host gives them, effective tempo and its source, engine rhythm clock, active note transforms (transpose, scale, sequencer, arpeggiator) |
| `list_instances` | Running KoniSynth instances with Agent control (one port each, 47800-47899) |
| `describe_parameters(match)` | Id, name, value, range, options and help of matching parameters (without `match`: groups and counts) |
| `get_parameters(ids)` | Current values: displayed text, exact real value, normalized position (0-1) and unit |
| `set_parameters(values)` | Batch change; text in the parameter's format ("2 kHz", "Saw Up"), real numbers, true/false or `{"normalized": x}`. The whole batch is validated first (an invalid value changes nothing); one undo step |
| `list_presets(category, match)` / `load_preset` / `save_preset(name, category, play_hint, play_low, play_high)` | Presets (the list gives the engine, how to play it and the recommended range; saving creates a new user preset, with an optional hint and range) |
| `play_notes(notes)` / `stop_notes` | Play a note, a chord ("C4 E4 G4") or a timed list, sample-accurate on the audio clock; times in seconds or, with `bpm`, in beats (an invalid note rejects the whole list) / release all notes and cancel the scheduled ones |
| `panic` | The PANIC button: silence, engines and effect tails reset, transport paused, rhythms stopped (also closes the agent session) |
| `request_control(task)` / `control_status` / `release_control(summary)` | Agent session: the user allows it once for 15 min to 2 h (a dialog in KoniSynth); during it the agent takes and releases control of the transport for any task without asking again. If the user plays while the agent has control, KoniSynth asks them whether to take it back. Take back control (button or a MIDI Learn button), PANIC or the end of the session close it; 10 s without messages drops control (the server pings every 3 s while it has it) |
| `record` / `stop_record` | With control: record the output to WAV and the incoming MIDI to .mid (Documents/KoniSynth/Recordings), like the REC button |
| `audition(notes, duration, tail, bpm, point)` | Play and measure (up to 10 s, from the notes' time 0): pitch and pitch curve (glide, vibrato, drift), level, envelope, spectrum (centroid, rolloff, flatness, octave bands, harmonics), stereo |
| `listen(seconds, point)` | Measure the last 0.05-10 s of output, whatever is sounding (also the user playing). Each capture is its own WAV; the result says how much was captured. `point`: `output` (what you hear) or `engine` (the engine with its own built-in effects, before the vocoder, added effects, Gain and limiter; also in `audition`) |
| `compare(reference_wav)` | Differences to a reference WAV supplied by the user (only audio you own or with a free license) |
| `generate(style, engine, count, amount, seed, reference_wav)` | New sounds with knowledge: factory preset of the style + mutation of the parameters that matter for its engine and the effects + style rules + listening check; ranked by similarity with a reference. Reproducible with `seed` |
| `render_stems(mid, output_folder, tracks, mix)` / `render_status` / `render_cancel` | Render a MIDI file to one WAV per track, each with its own preset, faster than real time and without touching what is sounding |
| `use_candidate(n)` / `mutate(amount)` | Load a generated candidate / vary the current sound |

### Mixing and mastering

These work on audio files, also with KoniSynth closed. They run the tools of [mastering/](../../mastering/README.md), a folder of the source
repository that is not part of the release zip or the downloaded bridge. If the bridge is not running from a clone of the
repository, set `KONI_MASTERING` to that folder in the environment of the MCP server. The Python used is the repository's `.venv` if there is one,
otherwise the bridge's; `KONI_MASTERING_PYTHON` chooses another.

| Tool | What it does |
|---|---|
| `mastering_status` | Which of these tools can be used on this computer, what is missing for the others (Python packages, programs, AI models) and how to get it |
| `analyze_mix(files, reference_curve, sections)` | Loudness, true peak, tonal balance, harshness, mono low end, width and energy map |
| `build_reference_curve(folder_path, output_json)` | Average tonal balance of reference recordings the user owns |
| `master_mix(source, output_wav, target_lufs, eq, stages)` | Tone and dynamics through KoniSynth's effects, in the order of `stages`, then gain and a true-peak limiter |
| `slice_samples(source, output_folder, mode, at, from_bpm, bpm, whole_words)` / `mix_tracks(tracks, output_wav, bpm)` | Cut a recording into samples, by phrases, hits or times / place samples and stems on a timeline |
| `write_midi(bpm, tracks, output_mid, chords)` | Write an arrangement as a MIDI file, checked bar by bar, ready for `render_stems` |
| `build_album(title, artist, tracks, output_folder)` | Gapless album tracks, CD image with cue sheet and singles from finished masters |
| `separate_stems(source, output_folder, compare_with)` | Drums, bass, other and vocals of a recording, measured and optionally written |
| `extract_voice(source, output_wav, centre, max_noise_reduction_db)` | Lead vocal of a song, without music, backing vocals, reverb or noise |
| `denoise_voice(source, output_wav, model)` / `extend_highs(source, output_wav)` | Remove noise from a voice / rebuild the missing highs of a recording |
| `transcribe_lyrics(audio, lyrics_file, model, engine)` | Transcription with times, how much of the lyrics is understood, and speaker changes with `small.en-tdrz` |
| `sketch_music(prompt, output_wav)` | Short sketch from a text (MusicGen: non-commercial use only) |
| `index_samples` / `find_samples` / `melody_stats` | Search a sample library by name / check a melody against its chords |
| `mastering_job(job, cancel)` | Wait for, or stop, a tool that takes more than 45 s |

A tool that lacks something does not start: its error lists each missing component and how to get it. Nothing is installed, no file is
overwritten, and a Whisper model is only downloaded with `allow_download`. The folder also has a [guide per task](../../mastering/skills/README.md).

#### Workflows

What to ask the agent for, and the tools it chains. Each guide explains the steps and what to listen for.

| Goal | Tools, in order | Guide |
|---|---|---|
| Know what a song needs | `build_reference_curve` → `analyze_mix` | [analyze-song](../../mastering/skills/analyze-song/SKILL.md) |
| Study a recording by parts | `separate_stems`, with `compare_with` for your own mix | [separate-stems](../../mastering/skills/separate-stems/SKILL.md) |
| Make vocal chops or sliced loops | `separate_stems` → `transcribe_lyrics` → `slice_samples` | [make-samples](../../mastering/skills/make-samples/SKILL.md) |
| Take the lead vocal of a song, in whole phrases | `extract_voice` → `slice_samples` with `whole_words` | [separate-stems](../../mastering/skills/separate-stems/SKILL.md) |
| Build a beat or a remix | `find_samples` / `slice_samples` → `mix_tracks` | [combine-samples](../../mastering/skills/combine-samples/SKILL.md) |
| Write an arrangement | `melody_stats` → `write_midi` → `render_stems` → `mix_tracks` | [write-arrangement](../../mastering/skills/write-arrangement/SKILL.md) |
| Join two sections or two songs | `write_midi` → `render_stems` | [write-bridge](../../mastering/skills/write-bridge/SKILL.md) |
| Master a song | `analyze_mix` → `master_mix` → `analyze_mix` | [process-chain](../../mastering/skills/process-chain/SKILL.md) |
| Clean up an old or noisy recording | `denoise_voice` (voice) or `extend_highs` | [separate-stems](../../mastering/skills/separate-stems/SKILL.md) |
| Release an album, a CD or singles | `master_mix` each song → `build_album` | [build-album](../../mastering/skills/build-album/SKILL.md), [make-cd](../../mastering/skills/make-cd/SKILL.md), [release-singles](../../mastering/skills/release-singles/SKILL.md) |

`render_stems` is the only one here that needs KoniSynth open with Agent control on. Without an agent, the same tools run from the command
line: `python mastering`.

## How it connects

Each KoniSynth instance with Agent control writes `%APPDATA%\KoniSynth\agent\<port>.json` with its port and a random
128-bit token, listens only on `127.0.0.1` and removes the file when it stops. Every request carries the token. The
server keeps one connection open and reconnects if KoniSynth restarts.

## Test

`test_e2e.py` starts the standalone with Agent control enabled (backing up and restoring the settings files), drives
every tool through a real MCP client and checks the results; `test_f3.py` checks the listening tools against known
values (A4 = 440 Hz, cutoff vs brightness, a 440 Hz sine reference, no stuck notes); `test_exact.py` checks exact
values and units, batch validation, invalid notes and the capture timing; `test_state.py` checks the clock and tempo
state. `test_link.py` (lost connections) and `test_mastering.py` (the mixing and mastering tools, also on simulated computers that lack
components) do not need KoniSynth:

```
.venv\Scripts\python test_e2e.py
.venv\Scripts\python test_f3.py
.venv\Scripts\python test_f4.py
.venv\Scripts\python test_exact.py
.venv\Scripts\python test_state.py
.venv\Scripts\python test_link.py
.venv\Scripts\python test_mastering.py
```

The analysis (`analysis.py`) needs the audio device running in the standalone (or the host playing).
