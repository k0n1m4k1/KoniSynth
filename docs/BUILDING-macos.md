# Building KoniSynth on macOS

**Status: built and working on Apple silicon.** An external tester built KoniSynth on a MacBook Pro M5 and uses it as
an Audio Unit in Logic Pro 13 (December 2026). KoniSynth is developed on Windows and Linux: the macOS configuration,
this guide and `tools/build-macos.sh` were prepared from the JUCE 9.0.4 sources and Apple's documentation, and Intel
Macs have not been reported yet. If something here does not match your Mac, the section
[What to send the author](#what-to-send-the-author) says what helps to fix it.

Each statement below is marked when it matters: *verified* (read in the code or in the cited documentation),
*estimate*, or *not verified*.

What gets built:

| Format | CMake target | Bundle | For |
|---|---|---|---|
| Audio Unit (AUv2) | `KoniSynth_AU` | `KoniSynth.component` | Logic Pro, GarageBand, MainStage |
| VST3 | `KoniSynth_VST3` | `KoniSynth.vst3` | Reaper, Ableton Live, Bitwig, Cubase... |
| CLAP | `KoniSynth_CLAP` | `KoniSynth.clap` | Reaper, Bitwig... |
| Standalone | `KoniSynth_Standalone` | `KoniSynth.app` | no host |

The Audio Unit is an instrument: type `aumu`, subtype `Ksyn`, manufacturer `Koni` (*verified*: `CMakeLists.txt`,
`IS_SYNTH TRUE`; JUCE `JUCEUtils.cmake:1903`). Logic Pro lists it as *AU Instruments > KoniSynth > KoniSynth*
(the name in the bundle is `KoniSynth: KoniSynth`; JUCE `juce_PlistOptions.cpp:334`).

AUv3 is not built: it needs the Xcode generator and an app that contains the extension, it runs sandboxed, and it adds
nothing in Logic Pro on a Mac that AUv2 does not give.

## Quick start without AI

One script checks the Mac, builds, signs, installs for your user and validates:

```
git clone https://github.com/k0n1m4k1/KoniSynth.git
cd KoniSynth
tools/build-macos.sh --check     # only diagnose: lists everything that is missing; builds and installs nothing
tools/build-macos.sh             # build; asks before installing or deleting anything
```

What it does, in order:

1. **Preflight.** macOS version, architecture (and that the shell is not running under Rosetta), Command Line Tools and
   their licence, SDK, clang, make, CMake version, git, GitHub access (or dependencies already downloaded), free disk
   space, a build folder left over from another architecture, write access to `~/Library/Audio/Plug-Ins`. All problems
   are listed together, each with its cause and the command that fixes it.
2. **Fixes.** It offers to open Apple's Command Line Tools installer, to run `brew install cmake` (only if Homebrew is
   already installed; it never installs Homebrew) and to delete a stale build folder. It asks `[y/N]` every time.
3. **Configure** and 4. **Build**, with the commands of [Manual build](#manual-build).
5. **Sign and check.** Ad-hoc signature, then for each bundle: it exists, `lipo -archs` gives the expected
   architecture, `codesign --verify` passes.
6. **Install** (asks): copies the AU, VST3 and CLAP to `~/Library/Audio/Plug-Ins/`. Never system folders, never `sudo`.
7. **Validate.** `auval -v aumu Ksyn Koni`; pluginval only if it is already installed. If auval fails it offers to
   restart the Audio Unit registrar and tries once more.

It always ends with a summary and writes `macos-report/report-<date>.txt` (plus the configure, build and auval logs).
It uploads nothing: attach the report to an issue yourself. Your home folder is written as `~` in it.

| Option | Effect |
|---|---|
| `--check` | Diagnose only. Builds, installs and deletes nothing |
| `--yes` | Answer yes to every question (for unattended runs) |
| `--universal` | arm64 + x86_64 instead of this Mac's architecture; build folder `build-mac-universal` |
| `--build-dir DIR` | Build folder (default `build-mac`) |
| `--jobs N` | Parallel jobs (default: `sysctl -n hw.ncpu`) |
| `--ninja` | Ninja generator instead of Unix Makefiles (Ninja must be installed) |
| `--cmake-arg ARG` | Extra CMake configure argument, repeatable (see [Without network](#without-network)) |
| `--install` / `--no-install` | Copy the plug-ins without asking / never copy them |
| `--no-validate` | Skip auval and pluginval |

| Exit code | Meaning |
|---|---|
| 0 | Done |
| 1 | Wrong usage |
| 2 | Preflight failed (nothing was built) |
| 3 | CMake configure failed |
| 4 | Build failed |
| 5 | A bundle is missing, has the wrong architecture or its signature does not verify |
| 6 | Copying the plug-ins failed |
| 7 | auval failed |
| 8 | pluginval failed |

The script is written for the `/bin/bash` 3.2 of macOS. It was syntax-checked (`bash -n`) and its flow was exercised
on Windows against stand-ins for the macOS tools before the first Mac build. shellcheck was not available.

There is no Makefile on purpose: `make` itself comes with the Command Line Tools, so a Makefile could not report the
most common problem, which is that they are missing.

## Requirements

| What | Minimum | Source | Check |
|---|---|---|---|
| macOS (to build and to run) | 11.0 | deployment target set in `CMakeLists.txt`; JUCE 9.0.4 `README.md`: "Apple Silicon macOS 11.0" | `sw_vers -productVersion` |
| Xcode Command Line Tools (a full Xcode also works, and is not needed) | Apple clang 14 (*estimate*: the code is C++20 and uses `<bit>`; JUCE itself asks for Xcode 12.4) | JUCE `README.md` | `xcode-select -p`, `xcrun clang --version` |
| macOS SDK | 11.0 (arm64) | Apple | `xcrun --show-sdk-version` |
| CMake | 3.22 | `CMakeLists.txt:1`, JUCE `README.md` | `cmake --version` |
| git | any | FetchContent | `git --version` |
| Network, first configure only | github.com | JUCE 9.0.4 and clap-juce-extensions (with its submodules), about 150 MB (*measured* on the Windows build tree) | `git ls-remote --tags https://github.com/juce-framework/JUCE.git refs/tags/9.0.4` |
| Free disk | about 3 GB, 5 GB universal (*estimate*: the Windows Release build tree measures 1.7 GB) | | `df -h .` |

Expected output on a ready Mac (versions will differ):

```
$ xcode-select -p
/Library/Developer/CommandLineTools          # or /Applications/Xcode.app/Contents/Developer
$ xcrun clang --version
Apple clang version 17.0.0 (clang-1700...)
$ xcrun --show-sdk-path
/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk
$ cmake --version
cmake version 3.31.6                          # 3.22 or later
$ uname -m
arm64                                         # x86_64 on an Intel Mac, or in a shell running under Rosetta
```

Installing what is missing (ask the owner of the Mac first; none of this is done silently by the script):

- Command Line Tools: `xcode-select --install` (Apple's installer window; about 1 GB). If a command answers "You have
  not agreed to the Xcode license agreements", run `sudo xcodebuild -license accept`.
- CMake: the `.dmg` from <https://cmake.org/download/> (drag *CMake* to *Applications*; the script looks in
  `/Applications/CMake.app/Contents/bin`; for the manual commands, add that folder to `PATH`), or `brew install cmake`
  if Homebrew is already installed.
- Nothing else. No Python, no Ninja, no Xcode application, no Apple developer account.

A shell under Rosetta (`sysctl -n sysctl.proc_translated` prints `1`) builds Intel binaries: use a native Terminal.

## Manual build

The same commands the script runs. From the repository root:

```
# Apple silicon, native (arm64)
cmake -S . -B build-mac -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build-mac --config Release \
      --target KoniSynth_AU KoniSynth_VST3 KoniSynth_CLAP KoniSynth_Standalone --parallel "$(sysctl -n hw.ncpu)"
```

```
# Universal (arm64 + x86_64): a separate build folder
cmake -S . -B build-mac-universal -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64"
cmake --build build-mac-universal --config Release \
      --target KoniSynth_AU KoniSynth_VST3 KoniSynth_CLAP KoniSynth_Standalone --parallel "$(sysctl -n hw.ncpu)"
```

On an Intel Mac, use `-DCMAKE_OSX_ARCHITECTURES=x86_64`.

- The first configure downloads JUCE and builds its helper tool (`juceaide`): a few minutes with little output.
- `Source/KoniSynth.cpp` is one large compilation unit, compiled once per format group: minutes without output are
  normal. The total build time on a Mac is *not measured*.
- Always name the targets. A plain `cmake --build build-mac` also builds `KoniBench` and two FM-1 test tools, none of
  which has been built on macOS.
- One build folder per architecture: CMake cannot change the architecture of a configured folder. Delete the folder
  (`rm -rf build-mac`) or use another one.

CMake options specific to macOS:

| Option | Default | Effect |
|---|---|---|
| `CMAKE_OSX_ARCHITECTURES` | this Mac's architecture | `arm64`, `x86_64` or `"arm64;x86_64"` |
| `KONISYNTH_MACOS_UNIVERSAL` | `OFF` | `ON` is the same as `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` |
| `CMAKE_OSX_DEPLOYMENT_TARGET` | `11.0` (set by `CMakeLists.txt`) | Oldest macOS the binaries run on |

The other options (`KONISYNTH_CLAP`, `KONISYNTH_EMBED_REPO_PATH`) are in [BUILDING.md](BUILDING.md);
`KONISYNTH_FAST_LINK` is for MSVC only.

Other generators: `-G Ninja` works the same way if Ninja is installed. `-G Xcode` needs the full Xcode application and
puts the same bundles in the same places; it is not needed for anything here.

### Without network

Give CMake local copies of both dependencies (JUCE at tag `9.0.4`; clap-juce-extensions at the commit in
`CMakeLists.txt`, cloned with `--recurse-submodules`):

```
tools/build-macos.sh --cmake-arg -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE \
                     --cmake-arg -DFETCHCONTENT_SOURCE_DIR_CLAP_JUCE_EXTENSIONS=/path/to/clap-juce-extensions
```

(or the same two `-D` arguments on the manual `cmake -S . -B ...` line).

## Where the bundles are

```
build-mac/KoniSynth_artefacts/Release/AU/KoniSynth.component
build-mac/KoniSynth_artefacts/Release/VST3/KoniSynth.vst3
build-mac/KoniSynth_artefacts/Release/CLAP/KoniSynth.clap
build-mac/KoniSynth_artefacts/Release/Standalone/KoniSynth.app
```

Check the architecture of each (expected `arm64`, or `x86_64 arm64` for a universal build):

```
lipo -archs build-mac/KoniSynth_artefacts/Release/AU/KoniSynth.component/Contents/MacOS/KoniSynth
```

## Signing and quarantine

On Apple silicon, macOS runs only signed code; an ad-hoc signature (no certificate, no Apple account) is enough, and
the linker already adds one to each binary (*verified*: Apple, "macOS Big Sur 11.0.1 Universal Apps Release Notes",
<https://developer.apple.com/documentation/macos-release-notes/macos-big-sur-11_0_1-universal-apps-release-notes>).
JUCE signs the VST3 bundle ad hoc after building it (*verified*: `JUCEUtils.cmake:1285`), but not the AU or the CLAP.
Sign the four bundles as a whole, so that their resources are sealed too:

```
for b in AU/KoniSynth.component VST3/KoniSynth.vst3 CLAP/KoniSynth.clap Standalone/KoniSynth.app; do
  codesign --force --deep -s - "build-mac/KoniSynth_artefacts/Release/$b"
  codesign --verify --deep --strict "build-mac/KoniSynth_artefacts/Release/$b" && echo "ok $b"
done
```

Quarantine: files built on your own Mac carry no quarantine flag. A bundle that arrived by download, AirDrop or a
messaging app does, and Gatekeeper then refuses to load it because it is not notarized. Remove the flag:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/KoniSynth.component
```

Builds for other people's Macs need a Developer ID signature, the hardened runtime and notarization. That is not set up
(see [Known problems](#known-problems-and-what-is-not-verified)).

## Install

Per user, without administrator rights:

```
mkdir -p ~/Library/Audio/Plug-Ins/Components ~/Library/Audio/Plug-Ins/VST3 ~/Library/Audio/Plug-Ins/CLAP
R=build-mac/KoniSynth_artefacts/Release
rm -rf ~/Library/Audio/Plug-Ins/Components/KoniSynth.component && ditto $R/AU/KoniSynth.component   ~/Library/Audio/Plug-Ins/Components/KoniSynth.component
rm -rf ~/Library/Audio/Plug-Ins/VST3/KoniSynth.vst3            && ditto $R/VST3/KoniSynth.vst3     ~/Library/Audio/Plug-Ins/VST3/KoniSynth.vst3
rm -rf ~/Library/Audio/Plug-Ins/CLAP/KoniSynth.clap            && ditto $R/CLAP/KoniSynth.clap     ~/Library/Audio/Plug-Ins/CLAP/KoniSynth.clap
```

The standalone runs from where it is (`open build-mac/KoniSynth_artefacts/Release/Standalone/KoniSynth.app`). The first
time, macOS asks for microphone access (the vocoder, the input monitor and the Polivoks external input use the audio
input); it plays without it.

Uninstall: delete those three bundles. Settings and user data are listed in [Files KoniSynth writes](#files-konisynth-writes).

Do not install the same Audio Unit in both `~/Library/Audio/Plug-Ins/Components` and
`/Library/Audio/Plug-Ins/Components`.

## Validate

```
auval -v aumu Ksyn Koni
```

`auval` is part of macOS and only sees an installed Audio Unit. The run must end with `AU VALIDATION SUCCEEDED.`.
Logic Pro validates Audio Units too and shows its result in the Plug-in Manager (*Compatibility* column). If auval
answers that it cannot find the component:

```
auval -a | grep -i koni                    # is it registered at all?
killall -9 AudioComponentRegistrar         # macOS rescans the Components folders; it restarts by itself
auval -v aumu Ksyn Koni
```

[pluginval](https://github.com/Tracktion/pluginval/releases) (optional; the Windows VST3 passes at strictness 10):

```
/Applications/pluginval.app/Contents/MacOS/pluginval --strictness-level 10 --validate-in-process build-mac/KoniSynth_artefacts/Release/VST3/KoniSynth.vst3
/Applications/pluginval.app/Contents/MacOS/pluginval --strictness-level 10 --validate-in-process ~/Library/Audio/Plug-Ins/Components/KoniSynth.component
```

[clap-validator](https://github.com/free-audio/clap-validator/releases) (optional):

```
clap-validator validate build-mac/KoniSynth_artefacts/Release/CLAP/KoniSynth.clap
```

`python Tests/run_all.py` does not run on macOS yet (it expects `KoniBench.exe`).

## Rescan in Logic Pro

1. Quit Logic Pro, install the component, open Logic Pro again.
2. If KoniSynth is not under *AU Instruments > KoniSynth*: *Logic Pro > Settings > Plug-in Manager*, find KoniSynth,
   select it and click *Reset & Rescan Selection*. The *Compatibility* column must not say *failed validation*.
3. Still not there: `killall -9 AudioComponentRegistrar`, then start Logic Pro again.
4. Last resort (*verified*: Apple, <https://support.apple.com/en-gb/122179>): *Full Audio Unit Reset* in the Plug-in
   Manager, or, with Logic closed, move the files out of `~/Library/Caches/AudioUnitCache`.

After every rebuild, quit Logic Pro before copying the new component.

## What to test in Logic Pro

Since macOS 11 the system can load an Audio Unit in a separate process instead of inside the host: Apple names two,
`AUHostingServiceXPC` for native code and `AUHostingServiceXPC_arrow` for Rosetta (*verified*: Apple, "Debugging
Out-of-Process Audio Units on Apple Silicon",
<https://developer.apple.com/documentation/audiotoolbox/debugging-out-of-process-audio-units-on-apple-silicon>). That
Logic Pro on Apple silicon always does so for third-party plug-ins is reported by plug-in developers, *not verified*
in Apple's documentation. Windows that the plug-in opens by itself (dialogs, menus, floating blocks) are where it
usually shows.

| # | Test | Expected |
|---|---|---|
| 1 | `auval -v aumu Ksyn Koni` | `AU VALIDATION SUCCEEDED.` |
| 2 | New software instrument track, *AU Instruments > KoniSynth > KoniSynth* (Stereo) | The editor opens; a note sounds |
| 3 | Play every engine from the MIDI keyboard for a few notes (selector in the top bar) | Sound in each; MT-32 is silent without ROMs, FM-1 without a firmware |
| 4 | Activity Monitor, *Kind* column: Logic Pro and the `AUHostingService...` process, if there is one | *Apple*, not *Intel* |
| 5 | Engine *Drum Machine*, start a rhythm, press Play in Logic at 90, 120 and 174 BPM | The rhythm starts with Logic and stays on its metronome |
| 6 | Same, with Logic stopped | Silence: with *Sync* on (the default) the rhythm only runs while the host plays |
| 7 | Same, turn *Sync* off | The rhythm runs on its own tempo, also with Logic stopped |
| 8 | Cycle (loop) 1, 2 and 4 bars, and a 3-beat cycle | Bar 1 of the pattern on every pass; note whether the first step after the jump is right |
| 9 | Tempo change in the middle of a region, and a tempo ramp | The rhythm follows without drifting |
| 10 | Start playback from the middle of a bar | The pattern enters at the right step |
| 11 | Engine *Casio VL-1*, built-in rhythm: tests 5 to 10 | Same |
| 12 | Hold a chord and press Play, Stop, and let the cycle jump | Note whether the held notes are cut |
| 13 | Save the project, close it, reopen it | Same sound and same parameter values |
| 14 | Record automation of 2 or 3 parameters (Touch), play it back | The right parameters move |
| 15 | Bounce in place and *Bounce > Project* (offline) of a part with the FM-1 or SNES engine | Same as real-time playback; no dropped notes |
| 16 | Right-click a knob: menu, *Set value*, *MIDI Learn* with a knob of the controller | Menus and dialogs appear in front of the editor and take the keyboard |
| 17 | Detach a block to a floating window, open *Options*-menu dialogs (About, Tuning, Skin), a file chooser (load a sample) | Each opens, stays in front and closes |
| 18 | Tooltips while hovering controls; computer keyboard as piano | Note what does not work |
| 19 | Load a second and a third instance; I/O buffer 32, 128 and 1024 samples | No clicks; note the CPU meter |
| 20 | *Agent (MCP)* on (only if you use it) | The LED lights; note whether the bridge connects |
| 21 | Standalone: microphone prompt, audio and MIDI device selection, the MIDI keyboard as input | Sound and MIDI |
| 22 | Side chain menu of the instrument in Logic | Note whether it appears (the plug-in has an optional stereo input) |

## Known problems and what is not verified

| Topic | State |
|---|---|
| Compilation with Apple clang | Done on Apple silicon (M5). A newer or older Apple clang may give a diagnostic the others do not: send the first error |
| Rhythm stopped while Logic is stopped | By design: *Sync* follows the host transport. Press Play or turn *Sync* off |
| Cycle whose length is not a multiple of the pattern | The pattern is re-anchored from the host position after the jump; the first step after the jump may be wrong. Not verified |
| Held notes cut on Play/Stop/cycle | Possible if Logic resets the Audio Unit at those moments: KoniSynth answers a reset with All Notes Off. Not verified |
| FM-1 engine CPU use | Its recompiler exists only for x86-64 on Windows and Linux; a Mac (arm64 or Intel) uses the interpreter, up to about 3 times slower on the heaviest firmware (*measured* on Windows) |
| AVX2 oscillator path | x86-64 only; on arm64 the scalar path is always used and the AVX2 box is not shown |
| Universal build | `Source/SimdAvx2.cpp` gets `-mavx2 -mfma` only for the x86_64 slice (`-Xarch_x86_64`). If the arm64 slice fails with an "unsupported option" or "unknown target feature" message for that file, send it |
| 950 parameters, no groups | Logic lists them flat in the automation menu. auval takes longer than with a small plug-in |
| Parameters added in later versions | Automation recorded in Logic survives only if new parameters get a higher JUCE version hint; today they are all 1. A rule to apply after the first public AU build |
| MPE | The Audio Unit does not declare MPE support to the host yet. Not verified in Logic |
| Program changes and SysEx from Logic | Whether Logic passes them to an instrument is not verified (DX7 bank loading, program change) |
| Floating windows, dialogs, menus | See tests 16 to 18: out-of-process hosting is where they usually fail |
| Agent (MCP) inside Logic | Opens a listening socket on 127.0.0.1; whether the Audio Unit host process allows it is not verified. Off by default |
| Microphone and `~/Documents` prompts | An ad-hoc signature changes with every build, so macOS may ask again after each rebuild |
| Distribution to other Macs | No Developer ID, hardened runtime or notarization: a downloaded build needs the quarantine flag removed by hand |
| `Tests/`, `KoniBench`, `tools/package_release.py` | Windows only (tests, bench) or Windows and Linux (packaging) for now |
| MTS-ESP | Loads `/Library/Application Support/MTS-ESP/libMTS.dylib` if a master is installed. Not tested |

## Files KoniSynth writes

| Path | Content |
|---|---|
| `~/Library/Application Support/KoniSynth/config.settings` | Global settings |
| `~/Library/Application Support/KoniSynth.settings` | Standalone window and audio device state (JUCE) |
| `~/Library/KoniSynth/` | User presets, user rhythms, the MCP bridge, the agent announcement |
| `~/Documents/KoniSynth/` | Recordings and, by default, the MT-32 ROM folder (macOS may ask for access to Documents) |

That the data folder is `~/Library/KoniSynth` and not inside *Application Support* is how the current code resolves it
on macOS; it may move before the first macOS release.

## What to send the author

Open an issue and attach:

1. `macos-report/report-<date>.txt`, and the `*-build.log` / `*-configure.log` / `*-auval.log` next to it if that step
   failed. Read them first; they contain tool versions, paths with your home folder written as `~`, and tool output.
2. If you built by hand: macOS version, Mac model, `xcrun clang --version`, `cmake --version`, the exact commands and
   the **first** error of the output.
3. Logic Pro version, and the number of each test above that failed, with what you saw.
4. For a crash: the newest report of *Logic Pro* or *AUHostingServiceXPC...* in
   `~/Library/Logs/DiagnosticReports/` (Console app > Crash Reports).
5. For a sound problem: engine, preset, tempo, buffer size, and a short bounce if you can.
