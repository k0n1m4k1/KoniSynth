<!-- KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt) -->

# Skills: one guide per task

Short guides for people and for AI agents, each about one task and the tools it uses. The commands run from the root of the repository. The
[MCP bridge](../../Agent/KoniSynth-mcp/README.md#mixing-and-mastering) has a tool for each. `python mastering check` says first what is missing.

| Task | Guide |
|---|---|
| Measure a finished song or a mix and say what to change, optionally against a reference | [analyze-song](analyze-song/SKILL.md) |
| Split a finished recording into drums, bass, other and vocals, to study its balance or to take a voice for a remix | [separate-stems](separate-stems/SKILL.md) |
| Cut a voice, a melody or a drum loop into clean samples, optionally fitted to a new tempo | [make-samples](make-samples/SKILL.md) |
| Place samples, loops and rendered stems on a timeline and add them into one mix, with levels, pan, fades and sidechain ducking | [combine-samples](combine-samples/SKILL.md) |
| Apply EQ, compression, saturation and limiting to a mix in a chosen order and measure what each stage does | [process-chain](process-chain/SKILL.md) |
| Write or develop a song as a multitrack MIDI file from a text score, check it and render it with KoniSynth presets | [write-arrangement](write-arrangement/SKILL.md) |
| Write a bridge, a transition between two sections, or a link between two songs | [write-bridge](write-bridge/SKILL.md) |
| Put finished masters in order with their gaps and levels and write the album tracks as a gapless whole | [build-album](build-album/SKILL.md) |
| Make a CD image, one WAV at 44.1 kHz and 16 bits plus its cue sheet, from an album | [make-cd](make-cd/SKILL.md) |
| Prepare songs to be published one by one, with their own ending, level and tags | [release-singles](release-singles/SKILL.md) |

Common rules: nothing is overwritten (a new version gets a new name), measurements support the decision but listening makes it, and recordings
of others stay private unless there is permission.

To use them as skills of an agent, copy or link the folders into the place where it looks for skills.
