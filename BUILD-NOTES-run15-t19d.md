<!-- Copyright (C) 2026 Circuit Center Inc -->
<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Build T19d: the WASM drag thresholds

2026-12-11. T19c plus one wxWidgets change (wx `cc/main` 7eee145, gitlink bumped in `seat/t19d-drag` 200caaf, merged `--no-ff` into `run15/main` as 96823c9): `wxSystemSettingsNative::GetMetric` in `src/wasm/settings.cpp` answers -1 (not supported) for `wxSYS_DRAG_X` and `wxSYS_DRAG_Y`; every other metric still answers 0. KiCad's `TOOL_DISPATCHER` falls back to its own `DragDistanceThreshold` (8 px) only on -1, so with 0 a press that moved one pixel was a drag: the router (which starts a track on a click only) passed it on and the selection tool drew a box. `wxSYS_DCLICK_X` and `wxSYS_DCLICK_Y` are left at 0: nothing in wx or KiCad reads them in this port (`src/wasm/mouse.cpp` detects double clicks with its own constants).

- Built 2026-12-11 17:25 to 17:44 EST: `engine build run15 done in 1156s (peak used 14 GB)`. Sources pcbjam 96823c9, kicad 81df2ba2, wx 7eee145, shared 7791275.
- **Kept as `/home/matthew/cc-engine/out/run15-T19d-keep`** (`kicad_editor.wasm` sha256 925391c4517211594384036726f1f59a4b95b8710bfe6536abb37c5149335c89). Island v0.2.3-cc32 pins it (local, not shipped). Before `mirrors.sh`: pcbjam `cc/main` fast forwarded to exactly 96823c9 and wx `cc/main` is 7eee145; kicad and shared are T19c's.

## Probes (island cc32 local, the local pair, GPU window, 1600 by 950 at 2.25, the example board, Edit mode)

1. Track tool armed by its tile, then a press on the board that moves 1 px or 4 px before release: before (T19c) no track started; after, each starts a track. A still click starts one on both. A 40 px press and drag box-selects and the selection tool takes over on both (KiCad's own behavior, unchanged).
2. Select tool: a still click selects the part on both; a click that moves 3 px selected nothing before and selects the part after; a 160 px drag box-selects; a drag on the selected part moves it (one `ev.edited`).
3. Island: `npm test` 2185 of 2185; e2e on Chromium `tool-start-i.spec.ts` and `firefox-pointer.spec.ts` 5 of 5; `m6-placement.spec.ts` 10 of 11 (Interactive Offset, train 19 item 5, fails as before).
