# T04 | Raylib visualization and block editor

## Agent prompt
Build a small, clean desktop sandbox around the existing serial solver. Read CONTRACTS A1/A3/A5 and PHYSICS P3/P5. Depends T02. Target C3 visual demonstration. GPU and JSON are not prerequisites.

## Requirements
- [ ] Enable optional Raylib target via CMake; use installed library/config or a clearly documented explicit dependency acquisition option. Keep default headless CPU build offline. Do not fetch automatically or install system packages without authorization. Handle missing display explicitly.
- [ ] Window default 1200x800 (resizable), dark theme, square main viewport, right toolbar and bottom status. Draw field with one allocated RGBA texture and reusable pixel vector; update texture once per rendered batch. Never issue a draw call per physics cell. Overlay construction grid and walls (block-level), source/probe markers. Use original simple colors, no Minecraft assets or emojis.
- [ ] Diverging color map: negative blue, zero dark neutral, positive amber. Fixed display amplitude scale (default +/-1), saturate only visual pixels, never change physics values. Make color scale and units visible; distinguish wall color. Render nonfinite values visibly as errors, never silently hide numerical failure.
- [ ] Editor maps viewport pixels to block coordinates, handles letterboxing and resize, ignores mouse outside viewport or over controls. Left paints wall, right erases; brush size 1..4. Only edit while paused; reset simulation after changes (may batch drag edits until mouse release). Source/probe tools added in T05.
- [ ] Controls: Space run/pause, N single step when paused, R reset fields, C clear scene with simple confirmation or explicit action, 1 wall, 2 erase or reserved absorber (document chosen mapping), 3 source, 4 probe when implemented. Backend selector appears only for actually compiled and usable backends; reset when switching. Default 16 steps per render batch, adjustable within bounded range. Show FPS, step count, simulated time, grid, backend and running state. Separate actual step throughput from FPS.
- [ ] Handle window close and resource lifetime via small RAII wrapper or clear reverse-order cleanup. Snapshot only when needed. UI exception/error must be visible; don't let a failed backend look active.

## Tests
| ID | Pass condition |
|---|---|
| U01 | pure coordinate conversion tests include viewport corners, resize, outside and toolbar |
| U02 | color map maps zero/positive/negative/saturation consistently |
| U03 | manual: place and erase wall, pause, resume, reset, single step; simulation remains valid |
| U04 | manual: resize and close without crash, no painting through toolbar |
| U05 | CLI and CPU-only build still work when GUI disabled |
| U06 | if GUI available, capture real screenshot/video of running pulse hitting wall |

## Exit
Record C3 partial visual demonstration and GUI availability. If Raylib/display unavailable complete pure mapping/color tests and mark GUI runtime blocked; never claim screenshots were generated. T05 adds sources and reusable scenes.
