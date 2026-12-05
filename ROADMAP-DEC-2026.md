# Roadmap — December 2026: rack layout review

Review of the rack layout of every engine and every block group, from standalone captures at 2560 × 1440 px (16:9,
150 % scaling), build `d41c651` (1.1.0). Only the visible part of each engine's rack was captured (no horizontal
scroll); effect, performance, input and macro groups were captured one or two at a time with the rest folded.

Pixel sizes are estimates read from the captures at 1:1 (physical pixels).

## Recurring patterns

| # | Pattern | Where |
|---|---|---|
| A | A 1U block alone in its column, with the space below it empty | Theremin, Stylophone, VL-1 Rhythm, FM LFO, N64 Effect, OPL LFO / Output, SNES (under Echo), Freq Shifter, Spring Reverb, Limiter, Chord Memory, Macros |
| B | Block too large for what it holds | Theremin Mod Patch, VL-1 and MT-32 Display, Master (2 knobs), Sequencer (1 knob), GUS Program |
| C | Controls floating in a block that is too tall (large gap above the knob row) | Omnichord, Drum Kit, ANS, 8-Bit / DPCM Driver |
| D | Truncated text | Famicom Expansion: "Overdr…"; MD LFO: "Stereo (headphones / M…" |
| E | Display that does not fill its space | Compressor: the curve is square (≈ 290 px) in a ≈ 300 × 560 px area; ≈ 140 px empty above and below |
| F | Control rows too far apart | Compressor: ≈ 370 px between the Thresh row and the Attack row |

## Engines

| Engine | Problem | Proposal |
|---|---|---|
| 1 Theremin | The row below the Theremin block is empty (≈ 1230 × 260 px). Mod Patch takes ≈ 700 px for 3 jacks. | Theremin at 2U with LFO 1 below. Narrower Mod Patch. |
| 2 VL-1 | The display is ≈ 1550 px wide for 9 digits. ≈ 390 × 330 px empty below VL-1 Rhythm. | Narrower display and VL-1 Rhythm at 2U, or Rhythm under the display. |
| 3 Stylophone | A single 1U block; ≈ 1100 × 300 px empty below. | Make it 2U (6 controls in 2 rows) or add a display (waveform or keys). |
| 4 Omnichord | Gap above the knobs (C). | Lower block height or move the knobs up. |
| 5 Drum Machine | Gap above the Drum Kit knobs (C). | Same as Omnichord. |
| 6 FM 6-Op | ≈ 870 × 330 px empty below FM LFO (A). | FM LFO at 2U, or widen FM 6-Op into that space. |
| 7 8-Bit | The Driver uses half the width for 5 controls. "Overdr…" is truncated (D). | Narrower Driver and wider Famicom Expansion. |
| 8 Polivoks | Fine. Mixer / VCF and the LFO continue off screen and were not seen whole. | Leave as is. |
| 9 ANS | 2 knobs floating between the display and the edge (C). | Knobs under the display, or a wider display. |
| 10 Mega Drive | Compact. Output text truncated (D). | Widen the label. |
| 11 SNES | ≈ 1400 × 330 px empty below SNES Echo (A). | Put SNES Envelope there or make Echo 2U. |
| 12 N64 | ≈ 380 × 330 px empty below N64 Effect (A). | N64 Effect under N64 Envelope, or at 2U. |
| 13 OPL | ≈ 540 × 330 px empty below OPL LFO / Output (A). | Make it 2U, or move it down next to OPL Rhythm. |
| 14 MT-32 | 1U Display block with an LCD ≈ 110 px tall (B). | Lower display and taller MT-32 row. |
| 15 GUS | The Program dropdown is oversized, with a large gap between it and the knobs (B / C). | Compact Program and knobs moved up. |
| 16 FM-1 | Fine: the panel fills the block. | Leave as is. |

## Effect, performance and input blocks

| Group | Problem | Proposal |
|---|---|---|
| COLOR | Fine after `d41c651`. | Leave as is. |
| AMPLIFIER | The 3rd row (Valve, Cab Type, Cab Mix) leaves a gap on the right. | Minor. |
| DYNAMICS | E and F in the Compressor. Transient and Sidechain are fine. | Wider curve filling the height (not square) and closer control rows. |
| MOD FX | Freq Shifter alone, ≈ 575 × 350 px empty below (A). | Make it 2U, or arrange Phaser, Flanger and Freq Shifter in 3 columns of 1U. |
| ENSEMBLE | Fine. | Leave as is. |
| SPACE | Spring Reverb alone, gap below (A). | Spring under Plate, and Echo at 2U with its display. |
| OUTPUT | Limiter alone (A). Master: 2 knobs in ≈ 720 px (B). | Limiter under Master and Media at 2U, or a narrow Master. |
| PLAY | Chord Memory alone (A). Sequencer: 1 knob in ≈ 720 px (B). | Chord Memory under Sequencer, both narrow, and Arpeggiator at 2U. |
| IN / MACROS | Macros: 1U with the row below empty (A). | Macros in 2 rows of 4 (2U). |

## Recommended order

| Order | Task | Effort |
|---|---|---|
| 1 | Pattern A: decide pairs and 2U blocks (only the block pairing in `Source/UI/Editor.h`). Covers 12 places. | Medium |
| 2 | Truncated text (D): 2 places. | Low |
| 3 | Compressor (E and F). | Low |
| 4 | Oversized blocks (B): minimum widths. | Medium |
| 5 | Floating controls (C). | Medium |
| 6 | Theremin and Stylophone: new content (display). | High; design decision pending |

## Issue #1: native macOS (Apple Silicon) with AU, and VL-1 rhythm synced to the DAW tempo

Request: Logic Pro on an Apple Silicon MacBook Pro; AU plugin; the VL-1 rhythm box following the host tempo.

### macOS ARM64 + AU: feasible, blocked by having no Mac to build and test on

| Item | State in the code | Work |
|---|---|---|
| Formats | `FORMATS VST3 Standalone` (`CMakeLists.txt:34`); AU is one word more. Codes `Koni` / `Ksyn` are valid for AU. | Add `AU` (only effective on Apple). |
| AVX2 path | `CMakeLists.txt:98-100`: universal build, AVX2 only in the x86_64 slice; arm64 compiles empty functions. | None. |
| FM-1 JIT | `Source/Fm1/Fm1Jit.h:16`: JIT only on Windows x64 / Linux x86-64; elsewhere the interpreter. | None to build. CPU on Apple Silicon not measured (the JIT gave ~3x on GHOULBOX on x86-64). |
| MTS-ESP | Client loads the library only if installed. | Test with a macOS master. |
| Third-party cores | Nuked-OPLL, Munt, msfa, TDA8425 / YM7128B: portable C/C++. | Compile with Apple Clang (not tried). |
| Build | Never compiled on macOS. | A Mac, or a CI runner on macOS arm64 (GitHub Actions; free for public repositories). |
| Validation | — | `auval -v aumu Ksyn Koni`, pluginval, load in Logic. |
| Distribution | No Apple Developer ID. | Without notarization users must clear the quarantine flag (`xattr -dr com.apple.quarantine`); arm64 binaries get an ad-hoc signature from the linker. Notarization needs the Apple Developer Program (99 USD / year). |

Risk: everything that fails only on Apple Clang, AU hosts or Logic would need a tester; the requester offered to be
one only implicitly (the reply asks).

### VL-1 rhythm synced to the host: done (685ab94)

- The VL-1 rhythm now follows the host tempo and position while the host plays, like the Omnichord and Drum Machine
  rhythms already did. Patterns, sounds and step lengths are unchanged: only the tick period (32 per quarter note).
- New parameter Rhythm Sync (`rhythmSync`, on by default) with a Sync switch in the VL-1 Rhythm, Omnichord Rhythm and
  Pattern headers. Off: each rhythm runs on its own clock and Tempo control, as the original instrument, even with a host.
- Measured with KoniBench (Rock 1, one hit per eighth note): no host 0.2291 s (130.9 BPM, as before); host at 120 BPM
  0.2500 s; host at 90 BPM from quarter note 0.25, 0.3333 s with the first hit at 0.1667 s; Sync off with a host at
  120 BPM, 0.2291 s.
- Not tested on screen: the Sync switch in the rhythm headers.

| Option | Effort | Notes |
|---|---|---|
| VL-1 host sync | Done (685ab94) | Measured with KoniBench `--host-bpm`. |
| AU in CMake | Very low | Effective only on macOS. |
| macOS CI build + `auval` | Medium | Needs a workflow in the repository (outward-facing; to be approved). |
| Signed and notarized macOS release | Medium + cost | Apple Developer Program. |
