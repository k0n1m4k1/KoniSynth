#!/bin/bash
# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# KoniSynth: check the environment, build, ad-hoc sign, optionally install and validate on macOS.
#
# Written for the /bin/bash 3.2 that ships with macOS: no associative arrays, no mapfile,
# no ${var,,}. Never uses sudo, never installs anything without asking, never uploads anything.
#
# Status: written on Windows, syntax-checked with "bash -n", NOT yet run on a Mac.
# Usage and exit codes: tools/build-macos.sh --help
# The commands it runs are the ones in docs/BUILDING-macos.md.

set -euo pipefail

SCRIPT_VERSION="1"

# ---------------------------------------------------------------------------------------------
# Constants
# ---------------------------------------------------------------------------------------------
MIN_MACOS="11.0"          # first macOS for Apple silicon; also the deployment target in CMakeLists.txt
MIN_SDK="11.0"            # first SDK that can target arm64
MIN_APPLE_CLANG="14"      # estimate: the code uses C++20 library features (<bit>); never built with Apple clang
DISK_GB_SINGLE=3          # estimate (a Windows Release build tree of this project measures 1.7 GB)
DISK_GB_UNIVERSAL=5       # estimate (two architectures)
DISK_GB_REBUILD=1         # estimate (build folder already configured)
PRODUCT="KoniSynth"
TARGETS="KoniSynth_AU KoniSynth_VST3 KoniSynth_CLAP KoniSynth_Standalone"
PLUGIN_ROOT="$HOME/Library/Audio/Plug-Ins"
JUCE_URL="https://github.com/juce-framework/JUCE.git"

EXIT_USAGE=1
EXIT_PREFLIGHT=2
EXIT_CONFIGURE=3
EXIT_BUILD=4
EXIT_VERIFY=5
EXIT_INSTALL=6
EXIT_AUVAL=7
EXIT_PLUGINVAL=8

# ---------------------------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------------------------
CHECK_ONLY=0
ASSUME_YES=0
UNIVERSAL=0
USE_NINJA=0
INSTALL_MODE="ask"        # ask | yes | no
VALIDATE=1
SELF_TEST=0
BUILD_DIR_ARG=""
JOBS_ARG=""
NUM_EXTRA=0
EXTRA_CMAKE_ARGS=()       # bash 3.2 with "set -u": always expand as ${EXTRA_CMAKE_ARGS[@]+"${EXTRA_CMAKE_ARGS[@]}"}

usage() {
    cat <<'EOF'
KoniSynth macOS build helper

Usage: tools/build-macos.sh [options]

Checks the machine, builds the Release AU, VST3, CLAP and Standalone, signs them ad hoc,
offers to copy the plug-ins to ~/Library/Audio/Plug-Ins and validates the Audio Unit with auval.
It asks before it installs or deletes anything, never uses sudo and never uploads anything.

Options:
  --check            Only diagnose: list everything that is missing and exit. Builds, installs
                     and deletes nothing (it only writes its report to macos-report/).
  --yes              Answer "yes" to every question (install missing tools with Homebrew if it
                     is already present, clean a stale build folder, copy the plug-ins,
                     restart the Audio Unit registrar).
  --universal        Build universal binaries (arm64 + x86_64) instead of this Mac's architecture.
  --build-dir DIR    Build folder (default: build-mac, or build-mac-universal with --universal).
  --jobs N           Parallel compile jobs (default: the number of CPUs, sysctl -n hw.ncpu).
  --ninja            Use the Ninja generator (must be installed) instead of Unix Makefiles.
  --cmake-arg ARG    Extra argument for the CMake configure step; may be repeated. Example, to
                     build without network access from copies of the two dependencies:
                       --cmake-arg -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE
                       --cmake-arg -DFETCHCONTENT_SOURCE_DIR_CLAP_JUCE_EXTENSIONS=/path/to/clap-juce-extensions
  --install          Copy the plug-ins to ~/Library/Audio/Plug-Ins without asking.
  --no-install       Do not copy the plug-ins (auval is then skipped: it needs the installed AU).
  --no-validate      Skip auval and pluginval.
  --self-test        Test this script's own helpers (any OS) and exit.
  -h, --help         Show this help.

Steps:
  1. Preflight: macOS version, architecture, Command Line Tools and licence, SDK, clang, make,
     cmake, git, GitHub access (or an existing build/_deps cache), free disk space, a build
     folder left over from another architecture, write access to ~/Library/Audio/Plug-Ins.
     Every problem is listed together, with its cause and the command that fixes it.
  2. Offers to fix what it can (asks first; --check never does).
  3. Configures (CMake, Release). The first time, CMake downloads JUCE from GitHub.
  4. Builds the four targets.
  5. Signs every bundle ad hoc and checks it: it exists, its architecture is the expected
     one (lipo -archs) and its signature verifies (codesign --verify).
  6. Offers to copy the AU, VST3 and CLAP to ~/Library/Audio/Plug-Ins.
  7. Runs auval (and pluginval, only if it is already installed).
  Always ends with a summary and a report in macos-report/ for you to send to the author.

Exit codes:
  0  everything done          5  a bundle is missing, has the wrong architecture
  1  wrong usage                 or its signature does not verify
  2  preflight failed         6  copying the plug-ins failed
  3  CMake configure failed   7  auval failed
  4  build failed             8  pluginval failed

Documentation: docs/BUILDING-macos.md
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        --check)        CHECK_ONLY=1 ;;
        --yes|-y)       ASSUME_YES=1 ;;
        --universal)    UNIVERSAL=1 ;;
        --ninja)        USE_NINJA=1 ;;
        --install)      INSTALL_MODE="yes" ;;
        --no-install)   INSTALL_MODE="no" ;;
        --no-validate)  VALIDATE=0 ;;
        --self-test)    SELF_TEST=1 ;;
        --build-dir)
            if [ $# -lt 2 ]; then echo "error: --build-dir needs a folder" >&2; exit "$EXIT_USAGE"; fi
            BUILD_DIR_ARG="$2"; shift ;;
        --build-dir=*)  BUILD_DIR_ARG="${1#--build-dir=}" ;;
        --jobs)
            if [ $# -lt 2 ]; then echo "error: --jobs needs a number" >&2; exit "$EXIT_USAGE"; fi
            JOBS_ARG="$2"; shift ;;
        --jobs=*)       JOBS_ARG="${1#--jobs=}" ;;
        --cmake-arg)
            if [ $# -lt 2 ]; then echo "error: --cmake-arg needs an argument" >&2; exit "$EXIT_USAGE"; fi
            EXTRA_CMAKE_ARGS[$NUM_EXTRA]="$2"; NUM_EXTRA=$((NUM_EXTRA + 1)); shift ;;
        --cmake-arg=*)  EXTRA_CMAKE_ARGS[$NUM_EXTRA]="${1#--cmake-arg=}"; NUM_EXTRA=$((NUM_EXTRA + 1)) ;;
        -h|--help)      usage; exit 0 ;;
        *)              echo "error: unknown option: $1 (see --help)" >&2; exit "$EXIT_USAGE" ;;
    esac
    shift
done

case "$JOBS_ARG" in
    ""|*[!0-9]*) if [ -n "$JOBS_ARG" ]; then echo "error: --jobs needs a positive number" >&2; exit "$EXIT_USAGE"; fi ;;
esac
if [ "$JOBS_ARG" = "0" ]; then echo "error: --jobs needs a positive number" >&2; exit "$EXIT_USAGE"; fi

# ---------------------------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------------------------
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd -P)"
ROOT="$(cd "$SCRIPT_DIR/.." && pwd -P)"   # real path: it is compared with the one in CMakeCache.txt
CMAKELISTS="$ROOT/CMakeLists.txt"

say()  { printf '%s\n' "$*"; }
step() { printf '\n== %s\n' "$*"; }

# version_ge A B: true if version A >= version B. Compares up to four numeric fields, as
# numbers (3.9 < 3.22), not as text.
version_ge() {
    local a="$1" b="$2" i x y
    for i in 1 2 3 4; do
        # The trailing dots matter: without a delimiter in the line, cut prints the whole line
        # for every field ("14" would read as 14.14.14.14).
        x="$(printf '%s....\n' "$a" | cut -d. -f"$i")"
        y="$(printf '%s....\n' "$b" | cut -d. -f"$i")"
        x="${x%%[!0-9]*}"; y="${y%%[!0-9]*}"
        x="${x:-0}"; y="${y:-0}"
        # 10# : a field such as "08" is decimal, not octal
        if [ "$((10#$x))" -gt "$((10#$y))" ]; then return 0; fi
        if [ "$((10#$x))" -lt "$((10#$y))" ]; then return 1; fi
    done
    return 0
}

# CMakeLists.txt is stored with CRLF line endings: strip the CR before parsing.
cmake_text() { tr -d '\r' < "$CMAKELISTS"; }

# The value that follows a keyword of juce_add_plugin, matched as a whole word
# (PLUGIN_CODE must not match PLUGIN_MANUFACTURER_CODE).
cmake_keyword() {
    cmake_text | awk -v key="$1" '$1 == key { print $2; exit }'
}

read_project_facts() {
    if [ ! -f "$CMAKELISTS" ]; then
        echo "error: $CMAKELISTS not found; run this script from a KoniSynth checkout" >&2
        exit "$EXIT_USAGE"
    fi
    CMAKE_MIN="$(cmake_text | sed -n 's/^cmake_minimum_required[ ]*([ ]*VERSION[ ]*\([0-9.]*\).*/\1/p' | head -n 1)"
    PROJECT_VERSION="$(cmake_text | sed -n 's/^project[ ]*([ ]*KoniSynth[ ]*VERSION[ ]*\([0-9.]*\).*/\1/p' | head -n 1)"
    MANU_CODE="$(cmake_keyword PLUGIN_MANUFACTURER_CODE)"
    PLUGIN_CODE="$(cmake_keyword PLUGIN_CODE)"
    IS_SYNTH="$(cmake_keyword IS_SYNTH)"
    JUCE_TAG="$(cmake_text | awk '$1 == "GIT_TAG" { print $2; exit }')"
    # With IS_SYNTH TRUE, JUCE builds a kAudioUnitType_MusicDevice: 'aumu'
    AU_TYPE="aumu"
    if [ -z "$CMAKE_MIN" ] || [ -z "$MANU_CODE" ] || [ -z "$PLUGIN_CODE" ] || [ -z "$JUCE_TAG" ]; then
        echo "error: could not read the CMake version, the plug-in codes or the JUCE tag from CMakeLists.txt" >&2
        exit "$EXIT_USAGE"
    fi
}

self_test() {
    local failed=0
    t() { # t A B expected(0 = A >= B)
        local got=1
        if version_ge "$1" "$2"; then got=0; fi
        if [ "$got" -ne "$3" ]; then echo "FAIL: version_ge $1 $2 -> $got, expected $3"; failed=1; fi
    }
    t 3.22 3.22 0;   t 3.22.1 3.22 0;  t 3.9 3.22 1;    t 3.31.6 3.22 0;  t 4.0 3.22 0
    t 3.21.9 3.22 1; t 11.0 11.0 0;    t 10.15.7 11.0 1; t 26.1 11.0 0;    t 15.6.1 15.6 0
    t 3.08 3.8 0;    t 14 14.0.3 1;    t 17.0.0 14 0
    read_project_facts
    say "CMakeLists.txt: cmake >= $CMAKE_MIN, version $PROJECT_VERSION, JUCE $JUCE_TAG,"
    say "                AU '$AU_TYPE' subtype '$PLUGIN_CODE' manufacturer '$MANU_CODE', IS_SYNTH $IS_SYNTH"
    t 14 14 0;       t 3 3.22 1;       t 12.4 11.0 0
    if [ "${#PLUGIN_CODE}" -ne 4 ] || [ "${#MANU_CODE}" -ne 4 ]; then echo "FAIL: the codes must have 4 characters"; failed=1; fi
    if [ "$failed" -eq 0 ]; then say "self-test: OK"; else say "self-test: FAILED"; fi
    return "$failed"
}

if [ "$SELF_TEST" -eq 1 ]; then
    if self_test; then exit 0; else exit 1; fi
fi

read_project_facts

# ask "question": true for yes. --yes answers yes; --check and a non-interactive stdin answer no.
ask() {
    local reply=""
    if [ "$CHECK_ONLY" -eq 1 ]; then return 1; fi
    if [ "$ASSUME_YES" -eq 1 ]; then say "$1 [y/N] y   (--yes)"; return 0; fi
    if [ ! -t 0 ]; then say "$1 [y/N] n   (not a terminal: assuming no)"; return 1; fi
    printf '%s [y/N] ' "$1"
    read -r reply || reply=""
    case "$reply" in
        y|Y|yes|YES|Yes) return 0 ;;
        *) return 1 ;;
    esac
}

# ---------------------------------------------------------------------------------------------
# This is a macOS script
# ---------------------------------------------------------------------------------------------
if [ "$(uname -s)" != "Darwin" ]; then
    say "This script builds KoniSynth on macOS, and this system is $(uname -s)."
    say "Windows and Linux: see docs/BUILDING.md."
    exit "$EXIT_PREFLIGHT"
fi

if [ "$(id -u)" -eq 0 ]; then
    say "Do not run this script as root or with sudo: it would leave root-owned files in your"
    say "home folder. Run it as your normal user."
    exit "$EXIT_PREFLIGHT"
fi

# ---------------------------------------------------------------------------------------------
# Build folder and report
# ---------------------------------------------------------------------------------------------
if [ -n "$BUILD_DIR_ARG" ]; then
    case "$BUILD_DIR_ARG" in
        /*) BUILD_DIR="$BUILD_DIR_ARG" ;;
        *)  BUILD_DIR="$ROOT/$BUILD_DIR_ARG" ;;
    esac
elif [ "$UNIVERSAL" -eq 1 ]; then
    BUILD_DIR="$ROOT/build-mac-universal"
else
    BUILD_DIR="$ROOT/build-mac"
fi

# Real path of the build folder, and never the repository itself or a folder that contains it:
# this script may offer to delete the build folder.
if [ -d "$BUILD_DIR" ]; then
    BUILD_DIR="$(cd "$BUILD_DIR" && pwd -P)"
else
    BUILD_PARENT="$(dirname "$BUILD_DIR")"
    if [ ! -d "$BUILD_PARENT" ]; then
        echo "error: the folder that would contain the build folder does not exist: $BUILD_PARENT" >&2
        exit "$EXIT_USAGE"
    fi
    BUILD_DIR="$(cd "$BUILD_PARENT" && pwd -P)/$(basename "$BUILD_DIR")"
fi
case "$ROOT/" in
    "$BUILD_DIR"/*)
        echo "error: the build folder cannot be the repository or a folder that contains it: $BUILD_DIR" >&2
        exit "$EXIT_USAGE" ;;
esac

# Local copies of the dependencies given on the command line: no download, no GitHub check
LOCAL_JUCE=0
LOCAL_CLAP=0
EXTRA_ARGS_TEXT=""
for arg in ${EXTRA_CMAKE_ARGS[@]+"${EXTRA_CMAKE_ARGS[@]}"}; do
    case "$arg" in
        -DFETCHCONTENT_SOURCE_DIR_JUCE=?*)                 LOCAL_JUCE=1 ;;
        -DFETCHCONTENT_SOURCE_DIR_CLAP_JUCE_EXTENSIONS=?*) LOCAL_CLAP=1 ;;
    esac
    EXTRA_ARGS_TEXT="$EXTRA_ARGS_TEXT \"$arg\""
done

REPORT_DIR="$ROOT/macos-report"
RUN_ID="$(date +%Y%m%d-%H%M%S)"
REPORT="$REPORT_DIR/report-$RUN_ID.txt"
LOG_CONFIGURE="$REPORT_DIR/$RUN_ID-configure.log"
LOG_BUILD="$REPORT_DIR/$RUN_ID-build.log"
LOG_AUVAL="$REPORT_DIR/$RUN_ID-auval.log"
LOG_PLUGINVAL="$REPORT_DIR/$RUN_ID-pluginval.log"
mkdir -p "$REPORT_DIR"

rep() { printf '%s\n' "$*" >> "$REPORT"; }

# Replace the home folder with "~" so that the report does not carry the user name.
sanitize_file() {
    local f="$1" tmp
    if [ ! -f "$f" ]; then return 0; fi
    tmp="$f.tmp"
    if sed "s|$HOME|~|g" "$f" > "$tmp" 2>/dev/null; then mv "$tmp" "$f"; else rm -f "$tmp"; fi
}

RESULT_PREFLIGHT="not run"
RESULT_CONFIGURE="not run"
RESULT_BUILD="not run"
RESULT_VERIFY="not run"
RESULT_INSTALL="not run"
RESULT_AUVAL="not run"
RESULT_PLUGINVAL="not run"
BUNDLE_LINES=""

finish() {
    local code=$?
    trap - EXIT
    {
        printf '\n[results]\n'
        printf 'preflight:  %s\n' "$RESULT_PREFLIGHT"
        printf 'configure:  %s\n' "$RESULT_CONFIGURE"
        printf 'build:      %s\n' "$RESULT_BUILD"
        printf 'bundles:    %s\n' "$RESULT_VERIFY"
        printf 'install:    %s\n' "$RESULT_INSTALL"
        printf 'auval:      %s\n' "$RESULT_AUVAL"
        printf 'pluginval:  %s\n' "$RESULT_PLUGINVAL"
        printf 'exit code:  %s\n' "$code"
        if [ -n "$BUNDLE_LINES" ]; then printf '\n[bundles]\n%s' "$BUNDLE_LINES"; fi
        if [ -f "$LOG_AUVAL" ]; then printf '\n[auval, last 40 lines]\n'; tail -n 40 "$LOG_AUVAL"; fi
        if [ "$code" -eq "$EXIT_CONFIGURE" ] && [ -f "$LOG_CONFIGURE" ]; then
            printf '\n[configure log, last 60 lines]\n'; tail -n 60 "$LOG_CONFIGURE"
        fi
        if [ "$code" -eq "$EXIT_BUILD" ] && [ -f "$LOG_BUILD" ]; then
            printf '\n[build log, last 80 lines]\n'; tail -n 80 "$LOG_BUILD"
        fi
    } >> "$REPORT" 2>/dev/null || true
    for f in "$REPORT" "$LOG_CONFIGURE" "$LOG_BUILD" "$LOG_AUVAL" "$LOG_PLUGINVAL"; do
        sanitize_file "$f" || true
    done

    step "Summary"
    say "preflight:  $RESULT_PREFLIGHT"
    say "configure:  $RESULT_CONFIGURE"
    say "build:      $RESULT_BUILD"
    say "bundles:    $RESULT_VERIFY"
    say "install:    $RESULT_INSTALL"
    say "auval:      $RESULT_AUVAL"
    say "pluginval:  $RESULT_PLUGINVAL"
    if [ -n "$BUNDLE_LINES" ]; then say ""; printf '%s' "$BUNDLE_LINES"; fi
    say ""
    say "Report: $REPORT"
    if [ -f "$LOG_CONFIGURE" ]; then say "Logs:   $REPORT_DIR/$RUN_ID-*.log"; fi
    say "Nothing has been uploaded. To report a problem, read the report first (your home folder is"
    say "written as ~) and attach it to an issue for the author, with the logs if the build failed."
    exit "$code"
}
trap finish EXIT

rep "KoniSynth macOS build report"
rep "date:            $(date '+%Y-%m-%d %H:%M:%S %z')"
rep "script version:  $SCRIPT_VERSION"
rep "options:         check=$CHECK_ONLY yes=$ASSUME_YES universal=$UNIVERSAL ninja=$USE_NINJA install=$INSTALL_MODE validate=$VALIDATE"
rep "KoniSynth:       $PROJECT_VERSION (CMakeLists.txt), JUCE $JUCE_TAG, cmake >= $CMAKE_MIN"
rep "Audio Unit:      $AU_TYPE $PLUGIN_CODE $MANU_CODE"
rep "build folder:    $BUILD_DIR"

# ---------------------------------------------------------------------------------------------
# 1. Preflight: collect every problem, then print them together
# ---------------------------------------------------------------------------------------------
ERRORS=""
WARNINGS=""
NUM_ERRORS=0
NUM_WARNINGS=0

add_error() { # title, why, fix
    NUM_ERRORS=$((NUM_ERRORS + 1))
    ERRORS="${ERRORS}  [$NUM_ERRORS] $1
        Why: $2
        Fix: $3
"
}

add_warning() { # title, why, fix
    NUM_WARNINGS=$((NUM_WARNINGS + 1))
    WARNINGS="${WARNINGS}  [$NUM_WARNINGS] $1
        Why: $2
        Fix: $3
"
}

NEED_CLT=0
NEED_CMAKE=0
NEED_NINJA=0
STALE_BUILD=0
STALE_REASON=""
INSTALL_POSSIBLE=1
HAVE_CLT=0
CMAKE_BIN=""
BREW_BIN=""
TARGET_ARCHS=""
HOST_ARCH=""
DEPS_CACHED=0

find_brew() {
    BREW_BIN=""
    if command -v brew >/dev/null 2>&1; then BREW_BIN="$(command -v brew)"
    elif [ -x /opt/homebrew/bin/brew ]; then BREW_BIN="/opt/homebrew/bin/brew"
    elif [ -x /usr/local/bin/brew ]; then BREW_BIN="/usr/local/bin/brew"
    fi
}

cmake_version_of() { # path of a cmake binary: its version, empty if it does not run
    "$1" --version 2>/dev/null | head -n 1 | awk '{ print $3 }' || true
}

# The first cmake that is new enough (PATH, Homebrew on Apple silicon and on Intel, CMake.app);
# if none is, the first one found, so that its version can be reported.
find_cmake() {
    local candidate first="" v
    CMAKE_BIN=""
    for candidate in "$(command -v cmake 2>/dev/null || true)" /opt/homebrew/bin/cmake /usr/local/bin/cmake \
                     /Applications/CMake.app/Contents/bin/cmake; do
        if [ -z "$candidate" ] || [ ! -x "$candidate" ]; then continue; fi
        if [ -z "$first" ]; then first="$candidate"; fi
        v="$(cmake_version_of "$candidate")"
        if [ -n "$v" ] && version_ge "$v" "$CMAKE_MIN"; then CMAKE_BIN="$candidate"; return 0; fi
    done
    CMAKE_BIN="$first"
    return 0
}

# The nearest existing ancestor of a path (the folder that would have to be writable).
existing_ancestor() {
    local p="$1"
    while [ ! -e "$p" ] && [ "$p" != "/" ]; do p="$(dirname "$p")"; done
    printf '%s' "$p"
}

cache_value() { # key: the value of a CMakeCache.txt entry, empty if absent
    local v=""
    if [ -f "$BUILD_DIR/CMakeCache.txt" ]; then
        v="$(grep "^$1:" "$BUILD_DIR/CMakeCache.txt" 2>/dev/null | head -n 1 | cut -d= -f2- || true)"
    fi
    printf '%s' "$v"
}

# "x86_64;arm64" and "arm64 x86_64" compare equal
normalise_archs() {
    printf '%s' "$1" | tr ';' '\n' | tr ' ' '\n' | grep -v '^$' | sort | tr '\n' ' ' | sed 's/ $//' || true
}

preflight() {
    local os_version sdk_path sdk_version clang_out clang_major cmake_version dev_dir translated hw_arm
    local free_kb need_gb free_gb dir anc cached_arch cached_gen cached_home wanted_gen git_bin cmake_fix

    ERRORS=""; WARNINGS=""; NUM_ERRORS=0; NUM_WARNINGS=0
    NEED_CLT=0; NEED_CMAKE=0; NEED_NINJA=0; STALE_BUILD=0; STALE_REASON=""; INSTALL_POSSIBLE=1; HAVE_CLT=0

    # --- macOS version -----------------------------------------------------------------------
    os_version="$(sw_vers -productVersion 2>/dev/null || echo 0)"
    rep "macOS:           $os_version ($(sw_vers -buildVersion 2>/dev/null || echo unknown))"
    rep "hardware:        $(sysctl -n hw.model 2>/dev/null || echo unknown), $(sysctl -n machdep.cpu.brand_string 2>/dev/null || echo unknown), $(sysctl -n hw.ncpu 2>/dev/null || echo '?') CPUs"
    if ! version_ge "$os_version" "$MIN_MACOS"; then
        add_error "macOS $os_version is older than $MIN_MACOS." \
                  "KoniSynth targets macOS $MIN_MACOS or later (the first version for Apple silicon)." \
                  "Update macOS in System Settings > General > Software Update."
    fi

    # --- Architecture ------------------------------------------------------------------------
    HOST_ARCH="$(uname -m)"
    hw_arm="$(sysctl -n hw.optional.arm64 2>/dev/null || echo 0)"
    translated="$(sysctl -n sysctl.proc_translated 2>/dev/null || echo 0)"
    rep "architecture:    uname -m = $HOST_ARCH, Apple silicon = $hw_arm, Rosetta = $translated"
    if [ "$translated" = "1" ]; then
        add_error "This shell runs under Rosetta (x86_64 translation) on an Apple silicon Mac." \
                  "The compiler would produce Intel binaries instead of native arm64 ones." \
                  "Use a native Terminal (Finder > Terminal > Get Info > untick \"Open using Rosetta\") or run: arch -arm64 /bin/bash tools/build-macos.sh"
    fi
    if [ "$UNIVERSAL" -eq 1 ]; then
        TARGET_ARCHS="arm64;x86_64"
    elif [ "$hw_arm" = "1" ]; then
        TARGET_ARCHS="arm64"
    else
        TARGET_ARCHS="$HOST_ARCH"
    fi
    case "$HOST_ARCH" in
        arm64|x86_64) ;;
        *) add_error "Unknown architecture: $HOST_ARCH." "Only arm64 and x86_64 Macs are supported." "Send the report to the author." ;;
    esac
    rep "target:          $TARGET_ARCHS"

    # --- Command Line Tools, licence, SDK, clang, make ---------------------------------------
    # /usr/bin/clang, git and make exist on every Mac as stubs that open an installer window when
    # the tools are missing: ask xcode-select first and do not touch the stubs without the tools.
    dev_dir="$(xcode-select -p 2>/dev/null || true)"
    if [ -z "$dev_dir" ] || [ ! -d "$dev_dir" ]; then
        NEED_CLT=1
        add_error "The Xcode Command Line Tools are not installed." \
                  "They provide the compiler (clang), git, make and the macOS SDK. Apple's own package, about 1 GB." \
                  "xcode-select --install   (a system window asks to confirm; wait for it to finish, then run this script again)"
        rep "developer dir:   none"
    else
        HAVE_CLT=1
        rep "developer dir:   $dev_dir"
        rep "CLT package:     $(pkgutil --pkg-info=com.apple.pkg.CLTools_Executables 2>/dev/null | awk '/version:/ { print $2 }' || true)"
        case "$dev_dir" in
            *Xcode*) rep "Xcode:           $(xcodebuild -version 2>/dev/null | tr '\n' ' ' || true)" ;;
        esac

        clang_out="$(xcrun clang --version 2>&1 || true)"
        case "$clang_out" in
            *icense*)
                add_error "The Xcode licence has not been accepted." \
                          "Until it is accepted, clang, git and make refuse to run." \
                          "sudo xcodebuild -license accept   (run it yourself: this script never uses sudo)"
                HAVE_CLT=0 ;;
            *"clang version"*)
                rep "clang:           $(printf '%s' "$clang_out" | head -n 1)"
                clang_major="$(printf '%s' "$clang_out" | head -n 1 | sed -n 's/.*clang version \([0-9]*\).*/\1/p')"
                if [ -n "$clang_major" ] && ! version_ge "$clang_major" "$MIN_APPLE_CLANG"; then
                    add_warning "Apple clang $clang_major is older than $MIN_APPLE_CLANG." \
                                "KoniSynth is C++20 and has been built only with a recent Apple clang (Apple silicon); older compilers are expected to fail (an estimate, not tested)." \
                                "Update the Command Line Tools: softwareupdate --list, then install the listed \"Command Line Tools\" update."
                fi ;;
            *)
                add_error "clang does not run: $(printf '%s' "$clang_out" | head -n 1)" \
                          "The Command Line Tools installation is incomplete or damaged." \
                          "Reinstall them: remove /Library/Developer/CommandLineTools yourself (it needs sudo), then run xcode-select --install"
                HAVE_CLT=0 ;;
        esac

        if [ "$HAVE_CLT" -eq 1 ]; then
            sdk_path="$(xcrun --show-sdk-path 2>/dev/null || true)"
            sdk_version="$(xcrun --show-sdk-version 2>/dev/null || true)"
            rep "SDK:             ${sdk_version:-unknown} at ${sdk_path:-not found}"
            if [ -z "$sdk_path" ] || [ ! -d "$sdk_path" ]; then
                add_error "No macOS SDK found (xcrun --show-sdk-path fails)." \
                          "The compiler needs the SDK headers and frameworks (AudioToolbox, Cocoa...)." \
                          "xcode-select --install   (or select a complete Xcode yourself: sudo xcode-select -s /Applications/Xcode.app)"
            elif [ -n "$sdk_version" ] && ! version_ge "$sdk_version" "$MIN_SDK"; then
                add_error "The macOS SDK is $sdk_version; $MIN_SDK or later is needed." \
                          "arm64 and the macOS $MIN_MACOS deployment target need the macOS 11 SDK or later." \
                          "Update the Command Line Tools: softwareupdate --list, then install the listed update."
            fi
            if ! xcrun --find make >/dev/null 2>&1; then
                add_error "make was not found (xcrun --find make fails)." \
                          "The build uses the Unix Makefiles generator; make comes with the Command Line Tools." \
                          "Reinstall the Command Line Tools: xcode-select --install"
            fi
            if ! xcrun --find lipo >/dev/null 2>&1; then
                add_error "lipo was not found (xcrun --find lipo fails)." \
                          "It is used to check the architecture of the built binaries." \
                          "Reinstall the Command Line Tools: xcode-select --install"
            fi
        fi
    fi

    # --- git ---------------------------------------------------------------------------------
    git_bin="$(command -v git 2>/dev/null || true)"
    if [ -z "$git_bin" ]; then
        add_error "git was not found." "CMake downloads JUCE and clap-juce-extensions with git." \
                  "xcode-select --install   (git comes with the Command Line Tools)"
    elif [ "$git_bin" = "/usr/bin/git" ] && [ "$HAVE_CLT" -eq 0 ]; then
        : # the stub of the missing Command Line Tools: already reported above
    else
        rep "git:             $(git --version 2>/dev/null || echo 'does not run')"
    fi

    # --- cmake -------------------------------------------------------------------------------
    find_brew
    find_cmake
    if [ -z "$CMAKE_BIN" ]; then
        NEED_CMAKE=1
        if [ -n "$BREW_BIN" ]; then
            add_error "CMake is not installed (need $CMAKE_MIN or later)." \
                      "CMake configures the build and downloads JUCE (open source, cmake.org)." \
                      "brew install cmake   (this script can run it for you after asking)"
        else
            add_error "CMake is not installed (need $CMAKE_MIN or later)." \
                      "CMake configures the build and downloads JUCE (open source, cmake.org)." \
                      "Download the macOS .dmg from https://cmake.org/download/ and drag CMake to Applications (this script looks in /Applications/CMake.app), or install Homebrew yourself (https://brew.sh) and run: brew install cmake"
        fi
    else
        cmake_version="$(cmake_version_of "$CMAKE_BIN")"
        rep "cmake:           ${cmake_version:-unknown} at $CMAKE_BIN"
        if [ -z "$cmake_version" ]; then
            add_error "CMake at $CMAKE_BIN does not run." "It is needed to configure the build." "Reinstall CMake from https://cmake.org/download/"
        elif ! version_ge "$cmake_version" "$CMAKE_MIN"; then
            NEED_CMAKE=1
            if [ -n "$BREW_BIN" ]; then cmake_fix="brew install cmake   (this script can run it for you after asking)"
            else cmake_fix="Install a current CMake from https://cmake.org/download/ (drag CMake.app to Applications)"
            fi
            add_error "CMake $cmake_version ($CMAKE_BIN) is older than $CMAKE_MIN." \
                      "CMakeLists.txt says cmake_minimum_required(VERSION $CMAKE_MIN)." "$cmake_fix"
        fi
    fi

    # --- Ninja (only with --ninja) -----------------------------------------------------------
    if [ "$USE_NINJA" -eq 1 ]; then
        if command -v ninja >/dev/null 2>&1; then
            rep "ninja:           $(ninja --version 2>/dev/null || echo unknown)"
        else
            NEED_NINJA=1
            add_error "--ninja was given but Ninja is not installed." \
                      "Ninja is an optional, faster replacement for make." \
                      "brew install ninja   (or run this script without --ninja: make is enough)"
        fi
    fi

    # --- Sources of JUCE and clap-juce-extensions: cached, or GitHub reachable -----------------
    DEPS_CACHED=0
    if [ -f "$BUILD_DIR/_deps/juce-src/CMakeLists.txt" ] \
       && [ -f "$BUILD_DIR/_deps/clap_juce_extensions-src/CMakeLists.txt" ] \
       && [ -f "$BUILD_DIR/_deps/clap_juce_extensions-src/clap-libs/clap/include/clap/clap.h" ] \
       && [ -d "$BUILD_DIR/_deps/clap_juce_extensions-src/clap-libs/clap-helpers/include" ]; then
        DEPS_CACHED=1
        rep "dependencies:    already in $BUILD_DIR/_deps"
    elif [ "$LOCAL_JUCE" -eq 1 ] && [ "$LOCAL_CLAP" -eq 1 ]; then
        DEPS_CACHED=1
        rep "dependencies:    local copies given with --cmake-arg"
    else
        if ! curl -fsSI --max-time 20 https://github.com >/dev/null 2>&1; then
            add_error "github.com cannot be reached." \
                      "On the first configure CMake downloads JUCE $JUCE_TAG and clap-juce-extensions (with its submodules) from GitHub, about 150 MB." \
                      "Check the network or proxy and run again. Without network: give local copies of both with --cmake-arg (see --help)."
        elif [ -n "$git_bin" ] && { [ "$git_bin" != "/usr/bin/git" ] || [ "$HAVE_CLT" -eq 1 ]; }; then
            if ! GIT_TERMINAL_PROMPT=0 git -c http.lowSpeedLimit=1000 -c http.lowSpeedTime=20 \
                    ls-remote --exit-code --tags "$JUCE_URL" "refs/tags/$JUCE_TAG" >/dev/null 2>&1; then
                add_error "git cannot read the tag $JUCE_TAG of $JUCE_URL." \
                          "CMake clones JUCE with git on the first configure." \
                          "Try: git ls-remote --tags $JUCE_URL refs/tags/$JUCE_TAG   and fix what it reports (proxy, certificates)."
            else
                rep "dependencies:    GitHub reachable, JUCE tag $JUCE_TAG found"
            fi
        fi
    fi

    # --- Free disk space (estimates) ---------------------------------------------------------
    if [ -f "$BUILD_DIR/CMakeCache.txt" ]; then need_gb="$DISK_GB_REBUILD"
    elif [ "$UNIVERSAL" -eq 1 ]; then need_gb="$DISK_GB_UNIVERSAL"
    else need_gb="$DISK_GB_SINGLE"
    fi
    free_kb="$(df -Pk "$ROOT" 2>/dev/null | awk 'NR == 2 { print $4 }' || true)"
    case "$free_kb" in
        ""|*[!0-9]*) add_warning "Could not read the free disk space." "df did not answer as expected." "Make sure about $need_gb GB are free (an estimate)." ;;
        *)
            free_gb=$((free_kb / 1048576))
            rep "disk:            $free_gb GB free, about $need_gb GB needed (estimate)"
            if [ "$free_kb" -lt $((need_gb * 1048576)) ]; then
                add_error "Only $free_gb GB free on the disk of $ROOT." \
                          "A Release build needs about $need_gb GB (an estimate: a Windows build tree of this project measures 1.7 GB)." \
                          "Free some disk space and run again."
            fi ;;
    esac

    # --- A build folder configured for something else -------------------------------------------
    if [ -f "$BUILD_DIR/CMakeCache.txt" ]; then
        cached_arch="$(cache_value CMAKE_OSX_ARCHITECTURES)"
        cached_gen="$(cache_value CMAKE_GENERATOR)"
        cached_home="$(cache_value CMAKE_HOME_DIRECTORY)"
        if [ "$USE_NINJA" -eq 1 ]; then wanted_gen="Ninja"; else wanted_gen="Unix Makefiles"; fi
        if [ -z "$cached_arch" ]; then cached_arch="$HOST_ARCH"; fi
        # Same folder reached through a symbolic link: not another source folder
        if [ -n "$cached_home" ] && [ -d "$cached_home" ]; then cached_home="$(cd "$cached_home" && pwd -P)"; fi
        if [ "$(normalise_archs "$cached_arch")" != "$(normalise_archs "$TARGET_ARCHS")" ]; then
            STALE_REASON="it was configured for \"$cached_arch\" and this run targets \"$TARGET_ARCHS\""
        elif [ -n "$cached_gen" ] && [ "$cached_gen" != "$wanted_gen" ]; then
            STALE_REASON="it was configured with the generator \"$cached_gen\" and this run uses \"$wanted_gen\""
        elif [ -n "$cached_home" ] && [ "$cached_home" != "$ROOT" ]; then
            STALE_REASON="it was configured from another source folder ($cached_home)"
        fi
        if [ -n "$STALE_REASON" ]; then
            STALE_BUILD=1
            add_error "The build folder $BUILD_DIR cannot be reused: $STALE_REASON." \
                      "CMake does not change the architecture, generator or source folder of a configured build folder; mixing them gives link errors." \
                      "Delete it (this script offers to, after asking), or use another one with --build-dir"
        fi
    fi

    # --- Write access to the user's plug-in folders -------------------------------------------
    for dir in "$PLUGIN_ROOT/Components" "$PLUGIN_ROOT/VST3" "$PLUGIN_ROOT/CLAP"; do
        anc="$(existing_ancestor "$dir")"
        if [ ! -w "$anc" ]; then
            INSTALL_POSSIBLE=0
            add_warning "No write access to $anc." \
                        "The plug-ins are copied to $dir; some installers leave these folders owned by root." \
                        "sudo chown -R \"\$(id -un)\" \"$PLUGIN_ROOT\"   (run it yourself: this script never uses sudo). The build itself is not affected."
        fi
    done
}

print_problems() {
    if [ "$NUM_ERRORS" -gt 0 ]; then
        say ""
        say "$NUM_ERRORS problem(s) to fix before building:"
        printf '%s' "$ERRORS"
    fi
    if [ "$NUM_WARNINGS" -gt 0 ]; then
        say ""
        say "$NUM_WARNINGS warning(s) (the build can go on):"
        printf '%s' "$WARNINGS"
    fi
    if [ "$NUM_ERRORS" -eq 0 ] && [ "$NUM_WARNINGS" -eq 0 ]; then
        say "Everything needed is present."
    fi
    {
        printf '\n[preflight] %s error(s), %s warning(s)\n' "$NUM_ERRORS" "$NUM_WARNINGS"
        printf '%s%s' "$ERRORS" "$WARNINGS"
    } >> "$REPORT"
}

step "1/7 Preflight: checking this Mac"
rep ""
preflight
print_problems

if [ "$CHECK_ONLY" -eq 1 ]; then
    if [ "$NUM_ERRORS" -gt 0 ]; then
        RESULT_PREFLIGHT="FAILED ($NUM_ERRORS problem(s), --check)"
        exit "$EXIT_PREFLIGHT"
    fi
    RESULT_PREFLIGHT="OK ($NUM_WARNINGS warning(s), --check)"
    say ""
    say "--check: nothing was built. Run tools/build-macos.sh to build."
    exit 0
fi

# ---------------------------------------------------------------------------------------------
# 2. Offer to fix what can be fixed from here (always asks; never Homebrew itself, never sudo)
# ---------------------------------------------------------------------------------------------
if [ "$NUM_ERRORS" -gt 0 ]; then
    step "2/7 Fixing what can be fixed from here"
    FIXED_SOMETHING=0
    WAIT_FOR_USER=0

    if [ "$NEED_CLT" -eq 1 ]; then
        say "The Xcode Command Line Tools are Apple's compiler package (clang, git, make, SDK; about 1 GB)."
        say "\"xcode-select --install\" opens a system window that downloads and installs them."
        if ask "Open the Command Line Tools installer now?"; then
            xcode-select --install || true
            WAIT_FOR_USER=1
            say "When the installer has finished, run this script again."
        fi
    fi

    if [ "$NEED_CMAKE" -eq 1 ]; then
        if [ -n "$BREW_BIN" ]; then
            say "CMake is the open-source build tool KoniSynth uses. Homebrew is already installed here"
            say "($BREW_BIN) and can install or update CMake in its own folder, without sudo."
            say "To remove it later: brew uninstall cmake"
            if ask "Run \"brew install cmake\" now?"; then
                if "$BREW_BIN" install cmake || "$BREW_BIN" upgrade cmake; then FIXED_SOMETHING=1; else say "Homebrew could not install CMake."; fi
            fi
        else
            say "CMake is missing and Homebrew is not installed. This script does not install Homebrew."
            say "Install CMake from https://cmake.org/download/ (drag CMake.app to Applications) and run again."
        fi
    fi

    if [ "$NEED_NINJA" -eq 1 ] && [ -n "$BREW_BIN" ]; then
        say "Ninja is an optional build tool. To remove it later: brew uninstall ninja"
        if ask "Run \"brew install ninja\" now?"; then
            if "$BREW_BIN" install ninja; then FIXED_SOMETHING=1; else say "Homebrew could not install Ninja."; fi
        fi
    fi

    if [ "$STALE_BUILD" -eq 1 ]; then
        case "$BUILD_DIR" in
            "$ROOT"/?*)
                say "The build folder $BUILD_DIR cannot be reused: $STALE_REASON."
                say "Deleting it removes only build output (and the downloaded copy of JUCE inside it)."
                if ask "Delete $BUILD_DIR and start a clean build?"; then
                    # Only a CMake build folder, never something that looks like a source tree
                    if [ -f "$BUILD_DIR/CMakeCache.txt" ] && [ ! -e "$BUILD_DIR/.git" ] && [ ! -e "$BUILD_DIR/CMakeLists.txt" ]; then
                        rm -rf "$BUILD_DIR"
                        FIXED_SOMETHING=1
                    else
                        say "It does not look like a plain CMake build folder: not deleted."
                    fi
                fi ;;
            *)
                say "The build folder $BUILD_DIR is outside the repository: this script does not delete it."
                say "Delete it yourself or choose another one with --build-dir." ;;
        esac
    fi

    if [ "$WAIT_FOR_USER" -eq 1 ]; then
        RESULT_PREFLIGHT="FAILED (waiting for the Command Line Tools installer; run again)"
        exit "$EXIT_PREFLIGHT"
    fi

    if [ "$FIXED_SOMETHING" -eq 1 ]; then
        step "1/7 Preflight again, after the fixes"
        rep ""
        rep "[second preflight]"
        preflight
        print_problems
    fi

    if [ "$NUM_ERRORS" -gt 0 ]; then
        RESULT_PREFLIGHT="FAILED ($NUM_ERRORS problem(s))"
        say ""
        say "Fix the problems listed above and run this script again. Nothing was built."
        exit "$EXIT_PREFLIGHT"
    fi
fi
RESULT_PREFLIGHT="OK ($NUM_WARNINGS warning(s))"

# ---------------------------------------------------------------------------------------------
# 3. Configure and build (the commands of docs/BUILDING-macos.md)
# ---------------------------------------------------------------------------------------------
if [ -n "$JOBS_ARG" ]; then JOBS="$JOBS_ARG"; else JOBS="$(sysctl -n hw.ncpu 2>/dev/null || echo 4)"; fi
if [ "$USE_NINJA" -eq 1 ]; then GENERATOR="Ninja"; else GENERATOR="Unix Makefiles"; fi

step "3/7 Configuring ($GENERATOR, Release, $TARGET_ARCHS)"
if [ "$DEPS_CACHED" -eq 0 ]; then
    say "The first configure downloads JUCE $JUCE_TAG and clap-juce-extensions and builds JUCE's helper tool:"
    say "expect a few minutes with little output."
fi
say "+ cmake -S \"$ROOT\" -B \"$BUILD_DIR\" -G \"$GENERATOR\" -DCMAKE_BUILD_TYPE=Release \"-DCMAKE_OSX_ARCHITECTURES=$TARGET_ARCHS\"$EXTRA_ARGS_TEXT"
rep ""
rep "[configure] cmake -S . -B $BUILD_DIR -G \"$GENERATOR\" -DCMAKE_BUILD_TYPE=Release \"-DCMAKE_OSX_ARCHITECTURES=$TARGET_ARCHS\"$EXTRA_ARGS_TEXT"
if ! "$CMAKE_BIN" -S "$ROOT" -B "$BUILD_DIR" -G "$GENERATOR" -DCMAKE_BUILD_TYPE=Release \
        "-DCMAKE_OSX_ARCHITECTURES=$TARGET_ARCHS" ${EXTRA_CMAKE_ARGS[@]+"${EXTRA_CMAKE_ARGS[@]}"} 2>&1 | tee "$LOG_CONFIGURE"; then
    RESULT_CONFIGURE="FAILED (see $LOG_CONFIGURE)"
    say ""
    say "CMake configure failed. The full output is in $LOG_CONFIGURE"
    exit "$EXIT_CONFIGURE"
fi
RESULT_CONFIGURE="OK"
rep "deployment target: $(cache_value CMAKE_OSX_DEPLOYMENT_TARGET)"

step "4/7 Building $TARGETS ($JOBS jobs)"
say "The main source file is one large compilation unit: several minutes with no new output are normal."
# shellcheck disable=SC2086  # TARGETS is a list of words on purpose
say "+ cmake --build \"$BUILD_DIR\" --config Release --target $TARGETS --parallel $JOBS"
rep "[build] cmake --build $BUILD_DIR --config Release --target $TARGETS --parallel $JOBS"
BUILD_START="$(date +%s)"
# shellcheck disable=SC2086
if ! "$CMAKE_BIN" --build "$BUILD_DIR" --config Release --target $TARGETS --parallel "$JOBS" 2>&1 | tee "$LOG_BUILD"; then
    RESULT_BUILD="FAILED (see $LOG_BUILD)"
    say ""
    say "The build failed. The first error is usually the useful one:"
    grep -n -m 5 -E 'error:|Error [0-9]|ld: |Undefined symbols' "$LOG_BUILD" || true
    say "The full output is in $LOG_BUILD"
    exit "$EXIT_BUILD"
fi
BUILD_SECONDS=$(( $(date +%s) - BUILD_START ))
RESULT_BUILD="OK (${BUILD_SECONDS} s)"

# ---------------------------------------------------------------------------------------------
# 4. Sign ad hoc, remove quarantine, and check every bundle
# ---------------------------------------------------------------------------------------------
ARTEFACTS="$BUILD_DIR/${PRODUCT}_artefacts/Release"
BUNDLE_AU="$ARTEFACTS/AU/$PRODUCT.component"
BUNDLE_VST3="$ARTEFACTS/VST3/$PRODUCT.vst3"
BUNDLE_CLAP="$ARTEFACTS/CLAP/$PRODUCT.clap"
BUNDLE_APP="$ARTEFACTS/Standalone/$PRODUCT.app"
VERIFY_FAILED=0

# True if the Mach-O file has exactly the architectures of TARGET_ARCHS.
archs_match() {
    local got want
    got="$(normalise_archs "$(xcrun lipo -archs "$1" 2>/dev/null || true)")"
    want="$(normalise_archs "$TARGET_ARCHS")"
    [ "$got" = "$want" ]
}

# sign_and_check label bundle
sign_and_check() {
    local label="$1" bundle="$2" binary="$2/Contents/MacOS/$PRODUCT" archs status="OK"
    if [ ! -d "$bundle" ] || [ ! -f "$binary" ]; then
        say "  $label: MISSING ($bundle)"
        BUNDLE_LINES="${BUNDLE_LINES}$label: MISSING  $bundle
"
        VERIFY_FAILED=1
        return 0
    fi
    # Ad-hoc signature ("-"): no certificate and no Apple ID; enough to load on the Mac that built it.
    if ! codesign --force --deep -s - "$bundle" >/dev/null 2>&1; then status="SIGNING FAILED"; VERIFY_FAILED=1; fi
    # Files built locally carry no quarantine flag; this only matters for a bundle copied from elsewhere.
    xattr -dr com.apple.quarantine "$bundle" >/dev/null 2>&1 || true
    if [ "$status" = "OK" ] && ! codesign --verify --deep --strict "$bundle" >/dev/null 2>&1; then
        status="SIGNATURE DOES NOT VERIFY"; VERIFY_FAILED=1
    fi
    archs="$(xcrun lipo -archs "$binary" 2>/dev/null || echo unknown)"
    if ! archs_match "$binary"; then status="WRONG ARCHITECTURE (expected $TARGET_ARCHS)"; VERIFY_FAILED=1; fi
    say "  $label: $status [$archs] $bundle"
    BUNDLE_LINES="${BUNDLE_LINES}$label: $status [$archs]  $bundle
"
}

step "5/7 Signing (ad hoc) and checking the bundles"
sign_and_check "AU        " "$BUNDLE_AU"
sign_and_check "VST3      " "$BUNDLE_VST3"
sign_and_check "CLAP      " "$BUNDLE_CLAP"
sign_and_check "Standalone" "$BUNDLE_APP"
if [ "$VERIFY_FAILED" -eq 1 ]; then
    RESULT_VERIFY="FAILED (see the list above)"
    exit "$EXIT_VERIFY"
fi
RESULT_VERIFY="OK (4 bundles, $TARGET_ARCHS, ad-hoc signed)"

# ---------------------------------------------------------------------------------------------
# 5. Offer to copy the plug-ins to the user's folders (never system folders, never sudo)
# ---------------------------------------------------------------------------------------------
INSTALLED=0
INSTALLED_AU="$PLUGIN_ROOT/Components/$PRODUCT.component"
INSTALLED_VST3="$PLUGIN_ROOT/VST3/$PRODUCT.vst3"
INSTALLED_CLAP="$PLUGIN_ROOT/CLAP/$PRODUCT.clap"

install_bundle() { # source, destination
    local src="$1" dst="$2"
    mkdir -p "$(dirname "$dst")" || return 1
    case "$dst" in
        "$PLUGIN_ROOT"/*/"$PRODUCT".*) rm -rf "$dst" ;;   # only ever a KoniSynth bundle in the user's plug-in folders
        *) return 1 ;;
    esac
    ditto "$src" "$dst" || return 1
    xattr -dr com.apple.quarantine "$dst" >/dev/null 2>&1 || true
    codesign --verify --deep --strict "$dst" >/dev/null 2>&1 || return 1
    return 0
}

step "6/7 Installing for this user"
if [ "$INSTALL_MODE" = "no" ]; then
    RESULT_INSTALL="skipped (--no-install)"
    say "Skipped (--no-install)."
elif [ "$INSTALL_POSSIBLE" -eq 0 ]; then
    RESULT_INSTALL="skipped (no write access to $PLUGIN_ROOT, see the warnings)"
    say "Skipped: no write access to $PLUGIN_ROOT (see the warnings above)."
else
    say "This copies the three plug-ins into your own Library (no administrator rights):"
    say "  $INSTALLED_AU"
    say "  $INSTALLED_VST3"
    say "  $INSTALLED_CLAP"
    say "A previous KoniSynth in those places is replaced. To uninstall, delete those three bundles."
    say "The standalone application is not copied; it stays at $BUNDLE_APP"
    if pgrep -x "Logic Pro" >/dev/null 2>&1 || pgrep -x "Logic Pro X" >/dev/null 2>&1; then
        say "Note: Logic Pro is running. Quit and reopen it afterwards to load the new build."
    fi
    if [ "$INSTALL_MODE" = "yes" ] || ask "Copy the plug-ins now?"; then
        if install_bundle "$BUNDLE_AU" "$INSTALLED_AU" \
           && install_bundle "$BUNDLE_VST3" "$INSTALLED_VST3" \
           && install_bundle "$BUNDLE_CLAP" "$INSTALLED_CLAP"; then
            INSTALLED=1
            RESULT_INSTALL="OK ($PLUGIN_ROOT/{Components,VST3,CLAP})"
            say "Copied."
        else
            RESULT_INSTALL="FAILED"
            say "Copying failed. Check the permissions of $PLUGIN_ROOT"
            exit "$EXIT_INSTALL"
        fi
    else
        RESULT_INSTALL="not installed (answered no)"
        say "Not copied. The bundles stay in $ARTEFACTS"
    fi
fi

# ---------------------------------------------------------------------------------------------
# 6. Validate: auval (part of macOS) and pluginval (only if already installed)
# ---------------------------------------------------------------------------------------------
run_auval() {
    say "+ auval -v $AU_TYPE $PLUGIN_CODE $MANU_CODE"
    if auval -v "$AU_TYPE" "$PLUGIN_CODE" "$MANU_CODE" > "$LOG_AUVAL" 2>&1; then
        if grep -q "AU VALIDATION SUCCEEDED" "$LOG_AUVAL"; then return 0; fi
    fi
    return 1
}

step "7/7 Validating"
FINAL_CODE=0
if [ "$VALIDATE" -eq 0 ]; then
    RESULT_AUVAL="skipped (--no-validate)"
    RESULT_PLUGINVAL="skipped (--no-validate)"
    say "Skipped (--no-validate)."
else
    if [ "$INSTALLED" -eq 0 ]; then
        RESULT_AUVAL="skipped (auval only sees an Audio Unit installed in a Components folder)"
        say "auval skipped: it only sees an Audio Unit installed in a Components folder."
    elif ! command -v auval >/dev/null 2>&1; then
        RESULT_AUVAL="skipped (auval not found)"
        say "auval not found (it is part of macOS: /usr/bin/auval)."
    else
        say "auval is Apple's Audio Unit validator; Logic Pro validates Audio Units too before it offers them."
        say "It takes a minute or two (KoniSynth has several hundred parameters)."
        if run_auval; then
            RESULT_AUVAL="PASSED"
            say "auval: AU VALIDATION SUCCEEDED"
        else
            say "auval did not pass. Last lines:"
            tail -n 15 "$LOG_AUVAL" || true
            say ""
            say "macOS keeps a registry of installed Audio Units (the AudioComponentRegistrar process); a"
            say "component that was just copied is sometimes not in it yet. Restarting that process"
            say "(killall -9 AudioComponentRegistrar) makes macOS scan the folders again. It is restarted"
            say "automatically and nothing else is closed; audio applications that are open keep running."
            if ask "Restart the Audio Unit registrar and run auval once more?"; then
                killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true
                sleep 3
                if run_auval; then
                    RESULT_AUVAL="PASSED (after restarting AudioComponentRegistrar)"
                    say "auval: AU VALIDATION SUCCEEDED"
                else
                    RESULT_AUVAL="FAILED (see $LOG_AUVAL)"
                    FINAL_CODE="$EXIT_AUVAL"
                    say "auval failed again. The full output is in $LOG_AUVAL"
                fi
            else
                RESULT_AUVAL="FAILED (see $LOG_AUVAL)"
                FINAL_CODE="$EXIT_AUVAL"
            fi
        fi
    fi

    PLUGINVAL_BIN=""
    if command -v pluginval >/dev/null 2>&1; then PLUGINVAL_BIN="$(command -v pluginval)"
    elif [ -x /Applications/pluginval.app/Contents/MacOS/pluginval ]; then PLUGINVAL_BIN="/Applications/pluginval.app/Contents/MacOS/pluginval"
    fi
    if [ -z "$PLUGINVAL_BIN" ]; then
        RESULT_PLUGINVAL="skipped (pluginval is not installed; optional)"
        say "pluginval is not installed: skipped (optional; https://github.com/Tracktion/pluginval/releases)."
    else
        say "+ pluginval --strictness-level 10 --validate-in-process \"$BUNDLE_VST3\""
        PLUGINVAL_OK=1
        if ! "$PLUGINVAL_BIN" --strictness-level 10 --validate-in-process "$BUNDLE_VST3" > "$LOG_PLUGINVAL" 2>&1; then PLUGINVAL_OK=0; fi
        if [ "$INSTALLED" -eq 1 ]; then
            say "+ pluginval --strictness-level 10 --validate-in-process \"$INSTALLED_AU\""
            if ! "$PLUGINVAL_BIN" --strictness-level 10 --validate-in-process "$INSTALLED_AU" >> "$LOG_PLUGINVAL" 2>&1; then PLUGINVAL_OK=0; fi
        fi
        if [ "$PLUGINVAL_OK" -eq 1 ]; then
            RESULT_PLUGINVAL="PASSED (strictness 10)"
            say "pluginval: passed"
        else
            RESULT_PLUGINVAL="FAILED (see $LOG_PLUGINVAL)"
            say "pluginval reported failures. The full output is in $LOG_PLUGINVAL"
            if [ "$FINAL_CODE" -eq 0 ]; then FINAL_CODE="$EXIT_PLUGINVAL"; fi
        fi
    fi
fi

# Versions of the hosts, for the report only (read-only)
for app in "/Applications/Logic Pro.app" "/Applications/Logic Pro X.app" "/Applications/GarageBand.app" "/Applications/MainStage.app"; do
    if [ -d "$app" ]; then
        rep "host:            $app $(defaults read "$app/Contents/Info" CFBundleShortVersionString 2>/dev/null || echo 'version unknown')"
    fi
done

if [ "$INSTALLED" -eq 1 ]; then
    say ""
    say "Next: open Logic Pro, create a Software Instrument track and choose"
    say "AU Instruments > KoniSynth > KoniSynth. If it is not listed, see \"Rescan in Logic Pro\" in"
    say "docs/BUILDING-macos.md."
fi

exit "$FINAL_CODE"
