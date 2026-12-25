---
name: build-album
description: Put finished masters in order with their gaps and levels and write the album tracks as a gapless whole. Use when several songs are ready to become an album.
---
<!-- KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt) -->

# Build an album

```json
{"title": "Album", "artist": "Artist", "songwriter": "Name", "year": 2026, "genre": "Electronic",
 "tracks": [{"file": "masters/one.wav", "title": "One"},
            {"file": "masters/two.wav", "title": "Two", "gap": 0.5, "gain": -0.8}]}
```

```
python mastering album album.json out/album_A
```

1. Order by energy and key: a clear opening, no two songs with the same tempo and colour together, the longest breath after the peak.
2. `gap` counts from the moment the previous song **stops being heard**, not from the end of its file. Default 2 s. Use 0 to 0.5 for a continuous album, or a negative value to overlap.
3. `gain` places each song by its role. A quiet song should stay quieter: do not level everything to the same LUFS.
4. The table shows loudness, loudest 3 s and true peak of each song. If it warns that the whole disc was lowered, fix that `gain` or overlap instead of accepting it.
5. Listen to every join: 15 s before and after.

Songs must arrive mastered ([process-chain](../process-chain/SKILL.md)). It writes to a new folder and never overwrites: use a new name for each version.
Ask the user for the songwriter's name: do not guess it. For the CD see [make-cd](../make-cd/SKILL.md), for separate songs [release-singles](../release-singles/SKILL.md).
