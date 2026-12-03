<!-- Copyright (C) 2026 Circuit Center Inc -->
<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Build T19b: the build to pin (T19a's layer bridge, and the board's objects of lane e14)

2026-12-03. T19a (`BUILD-NOTES-run15-t19a.md`) plus `seat/t19-objects` (`BUILD-NOTES-run15-t19-objects.md`: `kicadBoardObjectsGet`, `kicadBoardObjectsSet`, `kicadBoardNetsHighlight` in `cc_e14_objects_pcb.inc`), merged `--no-ff` into `run15/main` as 6050755, and one integrator line on top (27ca938): the objects apply ends in `syncAppearancePane`, so KiCad's own pane is rebuilt while it is on screen, else once when next shown.

- Checks on 27ca938: `check-run15-exports.sh --join`: `266 names registered in the merged image (259 kicad names), 121 of 121 run 15 names, 0 failures`; `syntax-check-run15.sh all`: seven PASS, `syntax-check: 0 failed`.
- Launched 12:42 EST from `/home/matthew/cc-w2/island/e0-occ`: `engine build run15 done in 1225s (peak used 22 GB)`, no undefined symbol (occ_service links with the e14 face). Sources pcbjam 27ca9389d6bf0d93d5aa0c22ac2e32b3c748f9d1, kicad 81df2ba2, wx 76a61cc, shared 7791275.
- **Kept as `/home/matthew/cc-engine/out/run15-T19b-keep`** (`kicad_editor.wasm` sha256 68adea4573d8977556e354da4b59b4ef4cb9628750ebfdd98420e6473799f20a). Island v0.2.3-cc30 pins it (local, not shipped). Before `mirrors.sh`: pcbjam `cc/main` fast forwarded to exactly 27ca938 (a descendant of 51b0706); kicad, wx and shared are T18c's.

## Probes on the build (island cc30 local, the local pair, GPU window, 1707 by 960 at 2.25, the example board)

1. Layer presets through the page in Edit mode: the picture changed 87 to 88 ms after each press (T19a's figure holds).
2. Objects: `objects.set` for a box (Tracks, Ratsnest) 35 to 45 ms and read back by `kicadBoardObjectsGet`; a 16 step Zones opacity drag reached the engine as 5 sets of 165 to 229 ms each (`SetDisplayOptions` recaches every item, KiCad's own cost per slider step), ending at 0.2.
3. `kicadBoardNetsHighlight`: GND lit by name (149 ms), cleared by the second press (60 ms); a click in the drawing left `lit` empty.
4. `kicadSelectionFilterSet` through the Objects tab: Tracks off read back off; All items 11 of 11, then 0, then 11, one set each (26 to 27 ms).
5. Not run: the island's e2e suite; an object change made with KiCad's chrome shown (the pane's immediate rebuild); the `.kicad_prl` after a save.
