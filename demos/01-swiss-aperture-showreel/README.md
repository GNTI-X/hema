# Demo 01: Swiss Aperture Showreel (1:1 Replication of `@stephanlivera`)

## Benchmark & Render Telemetry
- **Target Reference:** `stephanlivera-df17a2` (1920x1080 @ 60fps, 15.06s)
- **Hema Output:** `demo.mp4` (`1920x1080 @ 60fps`, `900 frames`, `15.0s`, AAC 48 kHz audio synced)
- **Wall-Clock Render Time:** **16.74 seconds** (~53.8 fps native Blood + Cairo + libx264, zero Chromium, zero GPU)
- **Automated Critic Score:** `PASS (100/100, warnings=0)`

## Reproduce
```bash
./dist/hema compose demos/01-swiss-aperture-showreel/film.json \
  --audio <track.mp4> \
  demos/01-swiss-aperture-showreel/demo.mp4
```

## Frame-by-Frame Scene Anatomy (8 Scenes, 15.0s)
| Scene | Time | Module | Visual Mechanics |
| :--- | :--- | :--- | :--- |
| 1 | `0.0s - 1.9s` | `swiss_aperture` | Pitch-black canvas (`#0A0A0D`), hairline concentric dial, 10-blade vermilion starburst, curved perimeter ring text, circular iris flood. |
| 2 | `1.9s - 3.5s` | `variable_wordmark` | Full vermilion canvas (`#EB4934`), independent per-letter horizontal stretch/condense wave settling into `HEMA` + italic serif `motion designer`. |
| 3 | `3.5s - 5.5s` | `easing_race` | Warm ivory (`#F3F1E8`) 6-track mathematical easing visualizer (`linear`, `ease-in-out`, `expo-out`, `back-out`, `elastic`, `bounce`) with live sparklines, motion-trailed dots, and bullseye targets. |
| 4 | `5.5s - 7.4s` | `morph_polygons` | Electric cobalt (`#2236F5`) canvas, continuous 120-vertex polar morph (`Circle -> Triangle -> 5-Point Star -> Organic Square`), 10 orbiting mini-shapes, and rotating crimson wireframes. |
| 5 | `7.4s - 9.4s` | `truchet_tiles` | Full-bleed generative Truchet quarter-arc tiling transitioning from a large white maze into dense vermilion interlocking loops. |
| 6 | `9.4s - 11.4s` | `morph_3d_cloud` | 576-vertex 3D perspective point-cloud and wireframe morphing continuously from a flat grid to a sphere to a rotating torus. |
| 7 | `11.4s - 13.0s` | `motion_blur_flash` | 3-beat directional motion-blur sequence: vertical cobalt blur on ivory (`FEEL`), horizontal black blur on acid chartreuse (`NEVER`), crisp white `LINEAR.` with slope graph on black. |
| 8 | `13.0s - 15.0s` | `aperture_outro` | Vermilion finale with expanding halo ring, spinning 10-blade black asterisk lockup, wordmark reveal, and hairline editorial footer. |

## Missing Engine Primitives Discovered & Added (Agent Learning Notes)
To replicate this video 1:1 without browser rendering, three low-level C/Cairo primitives were added to `pkg/media_ffi/csrc/hema_canvas.c` and bound in `pkg/media_ffi/src/media_ffi.blood`:
1. **`hema_draw_arc`:** Round-capped circular arc strokes (`cairo_arc`) required for Truchet quarter-arc tiling and precision dial arcs.
2. **`hema_draw_morph_shape`:** 120-vertex polar-coordinate continuous polygon morph (`fill` and `stroke` modes) interpolating smoothly between circle, triangle, 5-point star, and organic square.
3. **`hema_draw_text_scaled`:** Centered Pango vector path rendering with arbitrary independent `(sx, sy)` scaling (`cairo_scale`) for variable-width kinetic typography and multi-pass directional motion blur.
4. **Gotcha (Blood Checked Arithmetic):** Large prime hashes like `(gx + 17) * 73856093` trap on `i32` overflow in Blood. Use bounded bitwise/small-prime mixes masked with `& 255` for deterministic procedural tiling.
5. **Gotcha (UTF-8 Ring Text):** `hema_draw_ring_text` iterates byte-by-byte; use ASCII separators (`/`) rather than multi-byte UTF-8 characters (`·`) to avoid Pango invalid-UTF-8 warnings.
