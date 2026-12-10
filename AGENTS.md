# AGENTS.md

Instructions for an AI coding agent that helps a person build and test KoniSynth on their own computer: Windows x64,
Linux x86-64 or macOS. The person in front of the machine is "the human" below. The details live in
[docs/BUILDING.md](docs/BUILDING.md) (Windows, Linux) and [docs/BUILDING-macos.md](docs/BUILDING-macos.md) (macOS);
this file is the procedure. Do not copy those documents into your answers: follow them and cite them.

| Platform | State |
|---|---|
| Windows x64 | Built and tested (MSVC, Visual Studio 2022) |
| Linux x86-64 | Built and tested (Ubuntu 24.04, GCC 13.3) |
| macOS | Built and working on Apple silicon (M5, Logic Pro 13, Audio Unit), by an external tester. Intel Macs and the other formats not reported yet: report what you find |

## Rules, on every platform

1. **Diagnose first, read-only.** Run the checks of your platform and report *everything* that is missing in one
   list, each with its cause and the command that fixes it. Do not stop at the first problem.
2. **Ask the human and wait for a yes** before each of these: installing anything (say what it is, where it comes from,
   its size, whether it needs administrator rights and how to remove it); running anything with `sudo` or as
   administrator; starting a build (say which targets); deleting a build folder; copying plug-ins into the system's
   or the user's plug-in folders; restarting a system service. One yes covers one action.
3. **Never:**
   - upload, post or send anything (logs, reports, crash dumps, binaries): the human sends the report;
   - `git push`, change remotes, or commit unless the human asks;
   - change system or security settings (Gatekeeper, SIP, privacy permissions, Smart App Control, antivirus);
   - install a package manager (Homebrew, Chocolatey, Scoop...) on your own initiative;
   - send synthetic mouse or keyboard input to the desktop; what needs clicks is done by the human;
   - download ROMs, samples or any copyrighted content, or modify `Source/ThirdParty/` and the fetched dependencies;
   - patch the source to get past an error without saying so: stop, show the first error, propose.
4. **Report facts.** Paste the real output. What you could not run is "not tested". Never "it should work".

## What every build needs (from `CMakeLists.txt`)

| | |
|---|---|
| CMake | 3.22 or later (`CMakeLists.txt:1`) |
| Language | C++20 |
| Dependencies | JUCE 9.0.4 and clap-juce-extensions, cloned from github.com by CMake on the first configure (about 150 MB); everything else is in `Source/ThirdParty` |
| Targets | `KoniSynth_VST3`, `KoniSynth_CLAP`, `KoniSynth_Standalone`, `KoniSynth_AU` (macOS only), `KoniBench` (test renderer; Windows) |
| Output | `<build folder>/KoniSynth_artefacts/Release/<format>/` |
| Options | `KONISYNTH_CLAP` (ON), `KONISYNTH_FAST_LINK` (OFF; MSVC), `KONISYNTH_MACOS_UNIVERSAL` (OFF; macOS), `KONISYNTH_EMBED_REPO_PATH` (OFF; leave it off: it embeds this machine's path in the binary) |

Always name the targets in `cmake --build`. Use one build folder per platform and per architecture.

## Windows x64

Shell: PowerShell. Reference: [docs/BUILDING.md](docs/BUILDING.md), "Windows".

**1. Check.**

```powershell
git --version
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$vs
$cmake = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
& $cmake --version
```

Expected:

```
git version 2.x
C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools      (or ...\Community, or a newer version)
cmake version 3.31.6-msvc6                                         (3.22 or later)
```

- `vswhere.exe` missing or `$vs` empty: no Visual Studio with the C++ tools.
- The CMake that comes with Visual Studio is usually **not** on `PATH`: call it by its full path, as above. A `cmake`
  on `PATH` that is 3.22 or later works too.

**2. What may be missing** (ask before installing):

- *Visual Studio Build Tools 2022 or newer* with the workload **Desktop development with C++** (MSVC, Windows SDK and
  CMake), from <https://visualstudio.microsoft.com/downloads/>. Several GB, administrator rights, removed from
  *Installed apps* or the Visual Studio Installer.
- *Git for Windows*, <https://git-scm.com/download/win>.
- Only for the tests: Python 3 with numpy (use a virtual environment in the repository: `.venv`, which is ignored by git).

**3. Build** (say the targets and wait for the yes).

```powershell
& $cmake -S . -B build
& $cmake --build build --config Release --target KoniSynth_VST3 KoniSynth_CLAP KoniSynth_Standalone KoniBench
```

- CMake picks the newest Visual Studio. To force one: `-G "Visual Studio 17 2022" -A x64` on the first line.
- **Static runtime (`/MT`).** `CMakeLists.txt:28` links the C++ runtime statically: the binaries need no Visual C++
  Redistributable. Do not add one, and do not change the runtime. Check, from a *Developer PowerShell*:
  `dumpbin /dependents build\KoniSynth_artefacts\Release\VST3\KoniSynth.vst3\Contents\x86_64-win\KoniSynth.vst3`
  must list neither `MSVCP140.dll` nor `VCRUNTIME140.dll`.
- **`KONISYNTH_FAST_LINK`.** Release links with full link-time code generation, redone for each format after any
  change. `-DKONISYNTH_FAST_LINK=ON` makes it incremental: a one-file rebuild goes from 130 s to 34 s (measured), but
  the binaries use 18 to 23 % more CPU in the heaviest cases. Use `ON` only between development tests; a build that
  will be measured, shared or released uses the default `OFF` (reconfigure; the first link afterwards takes about
  57 s per format).
- The compiler runs many processes at once (MSBuild `/m` times MSVC `/MP`). If the human keeps working on the
  machine, append `-- /m:1 /p:CL_MPCount=<cores minus 2>` to the build line.
- `LNK1104` while linking means the binary is open (the standalone, a DAW, a validator still running): ask the
  human to close it; do not kill processes yourself.

**4. Validate.**

```powershell
$env:PLUGINVAL = "<path>\pluginval.exe"; pwsh -File tools\run_pluginval.ps1   # strictness 10; waits for the result and stops a pluginval that stays open after SUCCESS
clap-validator validate build\KoniSynth_artefacts\Release\CLAP\KoniSynth.clap
python Tests\run_all.py                                   # needs KoniSynth_VST3 + KoniBench in Release and numpy
$env:CLAP_VALIDATOR = "<path>\clap-validator.exe"; python Tests\run_all.py
```

[pluginval](https://github.com/Tracktion/pluginval/releases) and
[clap-validator](https://github.com/free-audio/clap-validator/releases) are optional downloads: use them if they are
already there, otherwise say they were skipped (or ask). Expected: pluginval ends with success at strictness 10;
clap-validator reports 0 failed; `run_all.py` reports every suite as passed.

**5. Offer the build.**

```
build\KoniSynth_artefacts\Release\VST3\KoniSynth.vst3        (a folder)   ->  C:\Program Files\Common Files\VST3\
build\KoniSynth_artefacts\Release\CLAP\KoniSynth.clap                     ->  C:\Program Files\Common Files\CLAP\
build\KoniSynth_artefacts\Release\Standalone\KoniSynth.exe                    runs from where it is
```

Copying into `C:\Program Files` needs administrator rights: ask, or let the human do it. Windows 11 Smart App Control
can block a freshly built unsigned binary; report it, do not turn it off.

## Linux x86-64

Reference: [docs/BUILDING.md](docs/BUILDING.md), "Linux". Tested on Ubuntu 24.04 (also inside WSL 2).

**1. Check.**

```sh
gcc --version | head -n 1
cmake --version | head -n 1
ninja --version
git --version
for p in build-essential cmake ninja-build pkg-config git libasound2-dev libjack-jackd2-dev libfreetype-dev \
         libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev \
         libxrender-dev libxi-dev; do dpkg -s "$p" >/dev/null 2>&1 || echo "missing: $p"; done
```

Expected:

```
gcc (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0     (GCC 13 or later; older versions are not tested)
cmake version 3.28.3                            (3.22 or later)
1.11.1
git version 2.43.0
                                        (no "missing:" line)
```

On a distribution without `dpkg`, find the equivalent packages; that mapping is not verified.

**2. What may be missing** (ask before installing; it needs `sudo`):

```sh
sudo apt install build-essential cmake ninja-build pkg-config git \
  libasound2-dev libjack-jackd2-dev libfreetype-dev libfontconfig1-dev \
  libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libxi-dev
```

WebKit and curl are not needed (`JUCE_WEB_BROWSER=0`, `JUCE_USE_CURL=0`). Removal: `sudo apt remove <the same list>`.

**3. Build** (say the targets and wait for the yes).

```sh
cmake -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux --target KoniSynth_VST3 KoniSynth_CLAP KoniSynth_Standalone
```

- Inside WSL, put the build folder on the Linux file system (for example `-B ~/konisynth-build-linux`), not on
  `/mnt/c`, and never share a build folder with a Windows build.
- With GCC, `juce::jmax<juce::int64>` and `jmin` with an explicit type fail to compile: the code uses `std::max` and
  `std::min` for that reason. If you see that error in new code, that is the cause.
- `KONISYNTH_FAST_LINK` has no effect here (MSVC only).

**4. Validate.**

```sh
pluginval --strictness-level 10 --validate-in-process build-linux/KoniSynth_artefacts/Release/VST3/KoniSynth.vst3
clap-validator validate build-linux/KoniSynth_artefacts/Release/CLAP/KoniSynth.clap
```

Both are optional downloads (same links as for Windows) and their results on Linux are not recorded in the
repository: report what you get. `Tests/run_all.py` does not run on Linux yet (it expects `KoniBench.exe`).
Minimum check without validators: the standalone starts and plays a note
(`build-linux/KoniSynth_artefacts/Release/Standalone/KoniSynth`), done by the human.

**5. Offer the build.**

```
build-linux/KoniSynth_artefacts/Release/VST3/KoniSynth.vst3     ->  ~/.vst3/
build-linux/KoniSynth_artefacts/Release/CLAP/KoniSynth.clap     ->  ~/.clap/
build-linux/KoniSynth_artefacts/Release/Standalone/KoniSynth        runs from where it is
```

A binary built on Ubuntu 24.04 needs glibc 2.38 or later on the machine that runs it.

## macOS (Apple silicon or Intel)

Reference: [docs/BUILDING-macos.md](docs/BUILDING-macos.md). It adds the Audio Unit (`KoniSynth_AU`) for Logic Pro,
GarageBand and MainStage. It has been built and run on an Apple silicon Mac (Logic Pro 13, Audio Unit); the development
machines are Windows and Linux, so a step may still fail on another Mac: report it.

**1. Check.** The script does the whole diagnosis and changes nothing with `--check`:

```sh
tools/build-macos.sh --check
```

Expected on a ready Mac: `Everything needed is present.` and exit code 0. Otherwise it prints a numbered list
(problem, why, fix) and exits with 2. The same checks by hand:

```sh
sw_vers -productVersion             # 11.0 or later
uname -m                            # arm64 on Apple silicon (x86_64 there means the shell runs under Rosetta)
xcode-select -p                     # /Library/Developer/CommandLineTools or .../Xcode.app/Contents/Developer
xcrun clang --version               # Apple clang version 14 or later
xcrun --show-sdk-version            # 11.0 or later
cmake --version                     # cmake version 3.22 or later
git --version
```

**2. What may be missing** (ask before installing):

- *Xcode Command Line Tools* (Apple; about 1 GB): `xcode-select --install` opens Apple's installer window. A full
  Xcode is not needed. Licence not accepted: the human runs `sudo xcodebuild -license accept`.
- *CMake* 3.22 or later: the `.dmg` from <https://cmake.org/download/>, or `brew install cmake` **only if Homebrew is
  already installed**. Do not install Homebrew.
- Nothing else: no Python, no Ninja, no Apple developer account.

The script offers these fixes itself and asks `[y/N]`. Without a terminal attached to its input it answers "no" to
everything, so run from an agent it never installs, deletes or copies anything unless you pass the flag for it.

**3. Build** (say the targets and wait for the yes).

```sh
tools/build-macos.sh --no-install                 # native architecture: arm64 on Apple silicon
tools/build-macos.sh --no-install --universal     # arm64 + x86_64, in build-mac-universal
```

It configures, builds the four targets, signs the bundles ad hoc and checks each one (exists, `lipo -archs`,
`codesign --verify`). Exit codes: 0 done, 2 preflight, 3 configure, 4 build, 5 bundle check, 6 install, 7 auval,
8 pluginval. `--yes` answers yes to every question: pass it only if the human agreed to every one of them (install
with Homebrew, delete a stale build folder, copy the plug-ins, restart the Audio Unit registrar).

By hand, the same commands (see "Manual build" in the macOS guide):

```sh
cmake -S . -B build-mac -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build-mac --config Release \
      --target KoniSynth_AU KoniSynth_VST3 KoniSynth_CLAP KoniSynth_Standalone --parallel "$(sysctl -n hw.ncpu)"
```

If the compiler stops, the first error is the one that matters: KoniSynth has only been compiled with MSVC and GCC.
Show it to the human and put it in the report. Do not edit the source to get past it unless the human asks.

**4. Validate.** `auval` only sees an installed Audio Unit, so this step needs the human's yes to copy the plug-ins
into `~/Library/Audio/Plug-Ins` (never `/Library`, never `sudo`):

```sh
tools/build-macos.sh --install                    # reuses the build; copies, then runs auval (and pluginval if installed)
auval -v aumu Ksyn Koni                           # by hand; must end with: AU VALIDATION SUCCEEDED.
```

If auval cannot find the component, the fix is `killall -9 AudioComponentRegistrar` (macOS restarts it and rescans):
ask first. pluginval and clap-validator are optional, as on the other platforms; commands in the macOS guide.

**5. Offer the build.**

```
build-mac/KoniSynth_artefacts/Release/AU/KoniSynth.component      ->  ~/Library/Audio/Plug-Ins/Components/
build-mac/KoniSynth_artefacts/Release/VST3/KoniSynth.vst3         ->  ~/Library/Audio/Plug-Ins/VST3/
build-mac/KoniSynth_artefacts/Release/CLAP/KoniSynth.clap         ->  ~/Library/Audio/Plug-Ins/CLAP/
build-mac/KoniSynth_artefacts/Release/Standalone/KoniSynth.app        open build-mac/.../Standalone/KoniSynth.app
```

Then hand over to the human, who does everything that needs clicks: quit and reopen Logic Pro, load
*AU Instruments > KoniSynth > KoniSynth*, and go through "What to test in Logic Pro" in the macOS guide (the rhythm of
the Drum Machine and of the VL-1 following Logic's tempo, transport and cycle is the first thing to try). If Logic does
not list the plug-in: "Rescan in Logic Pro" in the same guide.

## The report for the author

Collect, in a local folder, and tell the human where it is; **the human** attaches it to an issue:

1. Platform and versions: OS, CPU architecture, compiler, CMake, and `git rev-parse --short HEAD`.
2. The exact commands you ran and, for each step, passed or failed. On failure, the **first** error with some lines
   of context, and the full log as a file.
3. Validator output: auval (macOS), pluginval, clap-validator; or "skipped" and why.
4. What the human tested by hand and what they saw; what nobody tested, marked "not tested".
5. Everything you installed or changed on the machine, and how to undo it.

On macOS the script writes most of it to `macos-report/report-<date>.txt`, with the home folder replaced by `~`.
Before handing any report over, remove user names, e-mail addresses and absolute paths that identify the person.

## If the human asks you to change code

This file is about building. For a code change, the short version of the project's conventions:

- `Source/KoniSynth.cpp` is the only compilation unit of the plug-in; the headers under `Source/` are included by it,
  in order, and are not self-contained.
- Source files use CRLF line endings: do not convert them (no `sed -i` from Git Bash). Comments in the code are in
  Spanish; the interface, tooltips, preset names and the documentation are in English.
- A parameter's ID and the order of the `engine` choices are saved in presets and projects: never rename or reorder.
- Emulated engines are faithful to the hardware by default; anything "nicer than the original" is an option that is
  off by default. Hardware figures need a cited source.
- Keep the change minimal, verify it with a build and the tests of your platform, and leave commits and pushes to
  the human.
