---
name: release-singles
description: Prepare songs to be published one by one, with their own ending, level and tags. Use for singles, or to publish the songs of an album separately.
---
<!-- KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt) -->

# Prepare singles

- From an album: `python mastering album album.json out/album_A --singles`. Each song goes to `Singles/`, from its own master, with a 2 s fade after it stops being heard.
- One song alone: a plan with a single track, plus `--no-cd --singles`.

1. A single does not lead to another song. If the album version starts or ends inside a link, make a version with its own beginning and end ([write-bridge](../write-bridge/SKILL.md)).
2. Streaming services turn loud songs down to around -14 LUFS: a master at -9 gains nothing there and loses punch. Choose the level by sound.
3. True peak at or under -1 dBTP, because the lossy encoding raises peaks.
4. Deliver the 48 kHz, 24-bit WAV. Do not make it from an MP3 or from the CD image.
5. The WAV carries title, artist, songwriter, album, year and genre. The service asks for the cover and the ISRC separately.

Before publishing, confirm that every sample, voice and model can be used commercially: MusicGen output (CC BY-NC) and recordings of others cannot.
