# Demo 02: Continuous UI Morph Study (1:1 Replication of `@twoclipping`)

## Benchmark & Render Telemetry
- **Target Reference:** `twoclipping-5cba86` (`1440x1440 @ 60fps`, `14.06s`, 1:1 square loop)
- **Hema Output:** `demo.mp4` (`1440x1440 @ 60fps`, `840 frames`, `14.0s`, AAC 48 kHz audio synced)
- **Wall-Clock Render Time:** **51.16 seconds** (~16.4 fps at 1440x1440 square = 2.07M pixels/frame, native Blood + Cairo + libx264, zero Chromium)

## Reproduce
```bash
./dist/hema compose demos/02-ui-morph-study/film.json \
  --audio <track.mp4> \
  demos/02-ui-morph-study/demo.mp4
```

## Continuous Morph Timeline (8 Phases, 14.0s Seamless Loop)
| Phase | Time | UI State | Mechanics |
| :--- | :--- | :--- | :--- |
| 1 | `0.0s - 1.1s` | `Generate` Pill -> Spinner | Elevated obsidian pill (`draw_soft_shadow`), cursor click, smooth width collapse into circular arc spinner (`draw_arc`). |
| 2 | `1.1s - 2.2s` | Dynamic Island Mini Pill | Expands horizontally with orange-violet gradient rounded square art + 5 animated white equalizer bars. |
| 3 | `2.2s - 4.8s` | Dark Media Player Card | Expands into `680x360` dark player (`motion study 02 / made in code`), live cursor dragging scrubber thumb and updating timecodes. |
| 4 | `4.8s - 6.3s` | Volume Slider Pill | Collapses into sleek black pill with speaker icon and cursor-dragged volume bar. |
| 5 | `6.3s - 7.8s` | Toggle -> Segmented Control | Morphs into light-grey toggle switch, then expands into 3-tab `Day | Week | Month` segmented selector. |
| 6 | `7.8s - 10.6s` | Analytics Area-Chart Card | Expands into white analytics card (`84,320` total views), smooth shaded area chart (`fill_quad` strips + dark stroke), hover tooltip (`13,480`), clicks `Week` -> morphs to `19,204`. |
| 7 | `10.6s - 12.7s` | Live Command Palette | Morphs into searchable palette (`Type a command`), types `frame`, dynamically shrinks height from 5 rows to 2 rows with dark highlight on `Every frame is code`. |
| 8 | `12.7s - 14.0s` | Toast Pill -> `Generate` | Collapses to black checkmark toast pill (`Every frame is code`), then morphs cleanly back into `Generate` for a seamless loop. |

## Agent Learning Notes
- **Center-Anchored Coordinate Math:** By anchoring all morphing containers on `(w * 0.5, h * 0.5)`, the exact same `ui_morph_study` module works at `1440x1440` square, `1920x1080` landscape, or `1080x1920` vertical without rewriting coordinates.
- **Shaded Area Charts via `fill_quad`:** Plotting adjacent 4-vertex quads between `(x0, y0) -> (x1, y1)` and the chart baseline `gbot` produces clean anti-aliased area fills underneath line charts natively in Cairo.
- **Blood Type Inference Tip:** When mutating cursor coordinates across multiple `if / else if` branches, annotate `let cur_x: f64 = ...` explicitly so the Blood type checker locks the binding type immediately.
