<!-- Copyright (C) 2026 Circuit Center Inc -->
<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Build T19a: the layer bridge applies a burst of layer changes in one pass

2026-12-03, at the owner's word ("switching between viewports is taking me a long time for the board to redraw ... nearly instant on KiCad"), outside any train. One item, bindings only.

## Cause, as measured (production, island cc29 on T18c, the example board, 18 layers)

A layer preset in Edit mode took 0.9 to 2.2 s to repaint; the same press in Viewing mode 57 ms; a camera viewport in Edit mode about 90 ms. The page sent one `layers.visible` per changed layer and each `kicadLayersSetVisible` call blocked the engine's thread for 110 to 136 ms (k calls in one task: 1 call 93 to 219 ms, 4 calls 500 ms, 8 calls 1,000 ms, 16 calls 2,093 ms, linear). A CPU profile of 16 calls: 2,177 ms busy, of it `getImageData` 1,446 ms (under `getBitmapData`), `createMemoryContext` 225 ms, `drawImage` 107 ms, `wxDomSetImage` 84 ms: the wx Appearance pane rebuilt by `APPEARANCE_CONTROLS::OnBoardChanged` (the IPC handler's follow-up the binding mirrored), a bitmap per swatch and toggle, each read back from a canvas in this port. KiCad's own preset sets the whole visible set once.

## Change (pcbjam `seat/t19-layers` c56db6e, merged `--no-ff` into `run15/main` as ae568be; `wasm/bindings/pcbnew_embind.cpp` only)

- `pcbLayersSetVisible` queues its change; each call still queues a body on the apply coroutine, the first body to run takes every waiting change (one `SetVisibleLayers`, one `SyncLayersVisibility`, one `Refresh`, one `onLayersState`) and the others find none. No flag a dropped body could leave set. A layer no longer enabled at apply time is passed over.
- `syncAppearancePane`: the pane is rebuilt at once only while `IsShownOnScreen()`; otherwise it is marked stale and rebuilt once at its next `wxEVT_SHOW` (the host showing KiCad's chrome).
- No export added or renamed, no KiCad or wxWidgets file changed. `kicadLayersSetActive` is untouched.

## Checks

`check-run15-exports.sh --join`: `263 names registered in the merged image (256 kicad names), 118 of 118 run 15 names, 0 failures`. `syntax-check-run15.sh all`: PASS pcbnew, eeschema, symedit, fpedit, dsedit, kicad_editor, occ; `syntax-check: 0 failed`.

## Build

Launched 12:01 EST from `/home/matthew/cc-w2/island/e0-occ` with the launch line of `BUILD-NOTES-run15.md`: `engine build run15 done in 1584s (peak used 17 GB)` (wx rebuilt clean: the backend stamp dropped). Sources pcbjam ae568be8225a48cd25a5b7d0f656b2d4d294a72d, kicad 81df2ba2, wx 76a61cc, shared 7791275. Kept as `/home/matthew/cc-engine/out/run15-T19a-keep` (`kicad_editor.wasm` sha256 357bbff69be84d53f32e5e05b60579ed673ec11a8002328d9af642a244a6e589). NOT for pinning in a release if a later build of this train follows (the Objects exports are to join); island cc30 pins it locally only.

## Probes on the build (island v0.2.3-cc30 local, the local pair, GPU window, 1707 by 960 at 2.25)

1. Presets through the page's Viewports menu in Edit mode (Front, Back, All, All Copper, None): the picture changed 87 to 88 ms after the press each time (932 to 2,213 ms before); the painted frames' sizes equal the old road's (back 86,936, all 91,816, all copper 81,840, none 24,976 bytes).
2. Six F layers hidden in one task with the chrome held, then `kicadSetChrome(true)`: the Appearance pane showed exactly those six with the hidden eye. With the chrome shown, F.Cu shown again: the pane's eye followed at once.
3. Not run: the island's e2e suite; the mirrored wires fixture (no toolchain change).
