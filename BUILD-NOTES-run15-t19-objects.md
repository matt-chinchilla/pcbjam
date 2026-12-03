<!-- Copyright (C) 2026 Circuit Center Inc -->
<!-- SPDX-License-Identifier: GPL-3.0-or-later -->

# Train 19: the board's objects (lane e14, t19-objects)

## What it adds

`wasm/bindings/cc_e14_objects_pcb.inc` (namespace `cc_e14`, block `cc_e14_objects_pcb`), included once by `pcbnew_embind.cpp` after `cc_e13_pcb.inc`, outside any `KICAD_MERGED_EMBIND` guard. Three exports, listed in `run15-exports.txt` for lane e14:

- `kicadBoardObjectsGet()` returns `{"items": {<name>: {"visible"?, "opacity"?}}, "nets": [{"code", "name"}], "lit": [names]}`, or "" with no board frame. `<name>` is KiCad's own (`VisibilityLayerToString`), all 22 items; `visible` for every item but `shapes`, `opacity` for tracks, vias, pads, zones, shapes, bitmaps. The ratsnest's box is the frame's `m_ShowGlobalRatsnest`, the grid's `IsGridVisible()`.
- `kicadBoardObjectsSet(patch)` returns bool. The patch is checked synchronously (a board frame, every name KiCad's, each value only the keys its item takes, opacity 0 to 1); one coroutine run applies the whole patch as KiCad's panel does each control (Footprint Text's pull on References and Values kept; the ratsnest through `PCB_CONTROL::ToggleRatsnest`'s own steps; the grid through `SetGridVisibility`; the rest `PCB_EDIT_FRAME::SetElementVisibility` for the items that change only), `SetDisplayOptions` once when an opacity changed, one `Refresh()`. Never `APPEARANCE_CONTROLS::OnBoardChanged()`.
- `kicadBoardNetsHighlight(names)` returns bool. A JSON array of net names, each a net of the board above code 0, checked synchronously; one net through `PCB_ACTIONS::highlightNet` (KiCad's Nets panel's Highlight Net), several through the multi highlight of `BOARD_INSPECTION_TOOL::highlightNet`, none through `PCB_ACTIONS::clearHighlight`.

No KiCad or wxWidgets file is changed.

## Checks (seat tip ad40557, after `git merge run15/main` at ae568be)

`/home/matthew/cc-wave2/bin/gate.sh scripts/kicad/syntax-check-run15.sh --kicad /home/matthew/cc-engine-wt/e0-kicad all`

```
PASS pcbnew         pcbnew_embind.cpp subdir=pcbnew -DKICAD_MERGED_EMBIND (14684 ms)
PASS eeschema       eeschema_embind.cpp subdir=eeschema -DKICAD_MERGED_EMBIND (14439 ms)
PASS symedit        symedit_embind.cpp subdir=eeschema  (7409 ms)
PASS fpedit         fpedit_embind.cpp subdir=pcbnew  (10933 ms)
PASS dsedit         dsedit_embind.cpp subdir=pagelayout_editor  (6561 ms)
PASS kicad_editor   kicad_editor_embind.cpp subdir=common  (5866 ms)
PASS occ            pcbnew_embind.cpp subdir=pcbnew (13644 ms)
syntax-check: 0 failed
```

`scripts/kicad/check-run15-exports.sh`: `check-run15-exports: 266 names registered in the merged image (259 kicad names), 121 of 121 run 15 names, 0 failures`.

## What the build must probe

Through the island's `objects.get`, `objects.set` and `objects.light` (island unit `objects-i`) on Glasgow's board, Edit mode: each box and slider of the site's Objects tab changes the drawing and reads back; one `objects.set` takes one coroutine run (time it beside a `layers.visible`); `occ_service` links (the inc is outside the merged guard, as every lane face is).
