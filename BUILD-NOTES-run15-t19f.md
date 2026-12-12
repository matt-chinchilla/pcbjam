<!-- Copyright (C) 2026 Circuit Center Inc -->
<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Builds T19e and T19f: the router's press and drag

2026-12-11. T19d plus one KiCad change in `pcbnew/router/router_tool.cpp` and `router_tool.h` (seat `seat/t19e-drag-route`: kicad 5388c3b1 and 35c4b5fa, merged into `run15/main` as 7b7c8ad8 for T19e and b41b6763 for T19f; pcbjam gitlinks b733222 and 2e11ea2, merged as a1eb5a3 and 6089a1e).

- With the router on and idle, a left drag starts a route at the drag's origin, as a click there would (`updateStartItem` on a copy of the event placed at the origin), and is never passed on, so the selection tool draws no box. The press is held in `m_dragRouteOrigin` until its release; a drag whose route ended or never began while the button is still down is swallowed.
- While the button is held, each drag event moves the head through a motion event made of it (same modifiers, the pointer's position): the dispatcher sends no motion while a button is dragged, and `updateEndItem` reads a drag as a fast click at its origin. T19e passed the drag events themselves and so pinned the head at the press; its release fixed a route of zero length (island cc33, served locally only, superseded).
- The release moves the head to the release point; a release 20 screen pixels or more from the press ends the stretch there (`FixRoute` with force finish, as a double click does), nearer it is a click and the route goes on following the pointer. A route started by a click is unchanged.
- T19e built in 1046 s, T19f in 981 s (peak 14 GB). **Kept as `/home/matthew/cc-engine/out/run15-T19f-keep`** (`kicad_editor.wasm` sha256 11d5963074564bc5647a553e302c67de262e13db05cb4876b35519e90191f396). Island v0.2.3-cc34 pins it (local, not shipped). Before `mirrors.sh`: pcbjam `cc/main` fast forwarded to exactly 6089a1e, kicad `cc/main` is b41b6763, wx `cc/main` 7eee145.

## Probes (island cc34 local, the local pair, GPU window, 1600 by 950 at 2.25, the example board, Edit mode, Track on)

1. Press on open board, drag 150 px right and 40 px down in 30 steps, release: 2 new segments (78.5,113.5 to 81.81,116.81 to 88.69,116.81 mm), no selection event, Track still on. A second press and drag from that end continues it (4 more segments, the first leg's end re-split).
2. Press, move 12 px, release: no segment at the release, the route follows the pointer; a click places a corner and Esc ends it; click, move, click, Esc still places track; a second Esc returns to Select.
3. Presses that move 1 px and 4 px start a click route (T19d); a 40 px drag draws a stretch and selects nothing.
4. Select tool: a still click and a 3 px click select the part, a 160 px drag box-selects, a drag on the selected part moves it.
5. Read only: the board's Line tool and the schematic's Wire tool still box-select on a press and drag (13 and 10 items), the tool staying on.
