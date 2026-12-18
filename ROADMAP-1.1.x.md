# Roadmap — 1.1.x

Work planned for the 1.1.x maintenance releases, after 1.1.0 (December 2026). New engines go to 1.2.x.

Effort figures are estimates.

| # | Task | Estimated effort | Notes |
|---|---|---|---|
| 1 | (Done) **Real Super Saw** in the three Synth oscillators: non-equal detune spacing and curve, Mix knob, high-pass that follows the note, free phases. The four presets that imitated it now use it | 1-1.5 days | Figures to verify in Adam Szabo, "How to Emulate the Super Saw" (2010), and against a JP-8000 recording |
| 2 | (Done) **Audit of the common controls per engine** (ARP / SEQ / CHORD / scale bar / wheels / transport): the ones that do not apply are dimmed | 0.5-1 day | Last open item from the macOS tester's report (issue #1) |
| 3 | (Done) **TR-909 phases 4b, 4d, 4c**: step write (fixing TOTAL ACCENT), tracks and TAP. The 1.38 peak of the factory demo track stays: it is the faithful accent jump (documented in the manual) | 1-2 days | Brings the 909 memory to the level of the 727 |
| 4 | (Done) **Omnichord**: the current state is accepted for 1.1.x. Possible later refinements: rhythm patterns transcribed from recordings, measured drum decays, the OM-300 | 1-3 days | Not planned |
| 5 | (Done) **TR-707**: accepted as it is. With the Rhythm Library it plays at -21.5 LUFS against -22.0 of the 808 (measured) | — | To be reviewed only with real ROM dumps |
| 6 | **Factory rhythms of the TR-606 and TR-727** | 0.5 day + research | No confirmed source yet |
| 7 | **macOS data folders**: settings and data are split across `~/Library/KoniSynth` and *Application Support* | 2-4 h | Needs a migration of existing user data |
| 8 | **Minimum tempo per kit** | — | Pending a design decision |
