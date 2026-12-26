# Demo 06: Illustrated Recipe Animation (`HEMA NEGRONI`)

1:1 programmatic replication of Prompt Motion Reference 11 (`@Ror_Fly`, `ror-fly-9950f1`), rebranded to **HEMA NEGRONI** and rendered natively in **Hema v1.0.4** (Blood + Cairo/Pango + FFmpeg C FFI, zero Chromium).

## Render Telemetry & File Size Comparison

| Metric | Original (`@Ror_Fly`) | Hema v1.0.4 (`demo.mp4`) | Delta |
|---|---|---|---|
| Resolution & FPS | `1080x1080 @ 30fps` | `1080x1080 @ 60fps` | **2x frame rate** |
| Duration | `30.0s` (900 frames) | `30.0s` (1,800 frames) | Exact match |
| File Size | `4.0 MB` (`3,994,023 B`) | **`1.98 MB`** (`2,072,404 B`) | **50% smaller** |
| Render Time | N/A | **`39.07s`** (`46.1 fps` avg) | Native CPU |
| Audio | Video-only (silent) | 48 kHz AAC studio backing track | Added cleanly |

## How It Was Built (Agent Learning Notes)

1. **Frame-by-Frame Distillation:** Both halves (`0-15s` and `15-30s`) of the 30-second square reference were inspected at 1-second intervals before writing any code, mapping every beat: centered comic-outlined title -> header glide (`1.4-2.4s`), 4 tumbled ice drops (`2.6-5.5s`), three angled bottle pours with color blending (`6.5-21.3s`), orbiting barspoon stir (`21.5-25.5s`), orange peel twist + citrus mist (`25.6-28.0s`), and `CIN CIN! 1:1:1` finale (`28.0-30.0s`).
2. **Engine Primitives Leveraged:**
   - `fill_quad` for tapered rocks glass walls, thick glass base, 4 independently rotated ice cubes with internal specular facets, and 5-part angled bottle silhouettes (body, tapered shoulder, slender neck, tilted white label, foil collar).
   - `draw_text` + `draw_text_outlined` sharing the exact same `(x, y, align=1)` coordinates for 0px-error comic outlines on `HEMA NEGRONI` and step callouts.
   - `draw_arc` for the coiled orange peel ribbon perched on the right rim.
   - Parabolic 20-segment pour streams synced to continuous liquid height (`0.0..3.0 oz`) and live RGB color interpolation (pale gin -> ruby Campari -> deep crimson sweet vermouth) with an elliptical top meniscus.
3. **Visual QA Iteration Loop:** The first side-by-side inspection caught a baseline offset between `draw_text_centered` and `draw_text_outlined`, boxy bottle proportions, and upright ice cubes. Fixing all five items in `recipe_illustrated` (`pkg/core/src/composer.blood`) brought every keyframe into crisp 1:1 alignment.

## Reproduce

```bash
./dist/hema compose demos/06-illustrated-recipe/film.json demos/06-illustrated-recipe/demo.mp4
```
