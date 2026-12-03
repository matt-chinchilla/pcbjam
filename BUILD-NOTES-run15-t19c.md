<!-- Copyright (C) 2026 Circuit Center Inc -->
<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Build T19c: a tool started with no position, and the router's Allow DRC violations

2026-12-03. T19b (`BUILD-NOTES-run15-t19b.md`) plus `seat/t19c-router` (0400a0b), merged `--no-ff` into `run15/main` as 98d8194. Bindings only: kicad 81df2ba2, wx 76a61cc and shared 7791275 are T19b's.

## What changed

- **`kicadStartTool( name )`** (lane e1, `cc_e1_dispatch.inc`): one tool action of the live frame started by name as KiCad's own toolbar button starts it (`ACTION_TOOLBAR::onToolEvent`): `MakeEvent`, `SetHasPosition( false )`, `ProcessEvent`, on the frame's coroutine. The codes of `kicadRunAction`. Why: `kicadRunAction` and a key both go through `TOOL_MANAGER::RunAction`, which gives the event the cursor's position, and every tool that reads `aEvent.HasPosition()` (the router's `MainLoop`, the drawing tools, the wire tool) then primes itself there. A page's own tool button that sent the key started the tool wherever the pointer last stood on the drawing: the owner's report, the board's Track button "just grabs a seemingly random track". `kicadRunAction` is unchanged (a key's run keeps its position, which is KiCad's own behavior for a key pressed over the drawing).
- **`can_violate_drc`** in the `router` section's keys (`cc_e12_pcb.inc` `routerKeys`): DIALOG_PNS_SETTINGS' Allow DRC violations, read and set like the other switches. The router honors it in highlight collisions mode only (`ROUTING_SETTINGS::AllowDRCViolations`).

## Checks and the build

- On 98d8194: `check-run15-exports.sh --join`: `267 names registered in the merged image (260 kicad names), 122 of 122 run 15 names, 0 failures`; `syntax-check-run15.sh all`: `syntax-check: 0 failed`.
- Launched 15:45 EST from `/home/matthew/cc-w2/island/e0-occ` with the launch line of `BUILD-NOTES-run15.md`: `engine build run15 done in 1359s (peak used 14 GB)`, no undefined symbol. Sources pcbjam 98d819485357f701da9efb7d99ec6eb30bd8b717, kicad 81df2ba2, wx 76a61cc, shared 7791275.
- **Kept as `/home/matthew/cc-engine/out/run15-T19c-keep`** (`kicad_editor.wasm` sha256 7ef82e7fac86a299ab5e54b0e16306127e3fd1ae4598611efce9aab45abe41d8). Island v0.2.3-cc31 pins it (local, not shipped). Before `mirrors.sh`: pcbjam `cc/main` fast forwarded to exactly 98d8194 (a descendant of 27ca938).

## Probes on the build (island cc31 local, the local pair, GPU window, 1707 by 960, the example board)

1. Before, on T19b with island cc30 (the page pressing the tool's key): the pointer rested on the drawing, then pressed the page's Track button, then came back to the drawing with no press: a route was in hand (a new trace to the pointer, the board dimmed).
2. After, through the page's button and the island's `tool.start`: the same moves left no route; the reader's own click on a via then started the route there.
3. Router in highlight collisions mode (`mode` 0) with `can_violate_drc` false: a route from a via onto another net's pad lit the pad in KiCad's collision green, and a click there placed nothing. With `can_violate_drc` true (read back from the engine), the same click placed the segment over the pad.
4. Not run: the island's e2e suite; `kicadStartTool` in the symbol, footprint and drawing sheet editors.
