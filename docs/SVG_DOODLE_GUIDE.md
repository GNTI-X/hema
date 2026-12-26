# Hema v0.5.0: SVG & Smooth Bezier Whiteboard Doodle Guide

Hema's whiteboard doodle engine draws smooth $C^1$ Catmull-Rom cubic Bezier curves (`cairo_curve_to` with De Casteljau partial-stroke splitting) using real transparent studio hand photography and low-volume procedural pencil foley.

## 1. Quick Start: Drawing Any SVG File

```bash
# Default right-handed studio artist
hema doodle --svg examples/neural_brain_rocket.svg ./brain_doodle.mp4 --title "NEURAL ARCHITECTURE"

# Left-handed studio artist (horizontally flipped hand sprite + mirrored tip anchor)
hema doodle --svg examples/neural_brain_rocket.svg ./brain_doodle_left.mp4 --left-hand --title "NEURAL ARCHITECTURE"
```

## 2. Supported SVG Path Commands

Hema's native Blood SVG parser (`pkg/core/src/svg_path.blood`) extracts every `<path d="...">` element in document order and supports both absolute (uppercase) and relative (lowercase) path commands:

| Command | Meaning | Notes |
| :--- | :--- | :--- |
| `M` / `m` | Move to | Starts a new stroke subpath |
| `L` / `l` | Line to | Straight segment from current point |
| `H` / `h` | Horizontal line to | Updates X while holding Y constant |
| `V` / `v` | Vertical line to | Updates Y while holding X constant |
| `C` / `c` | Cubic Bezier curve | Sampled smoothly along the curve for hand tracking |
| `Q` / `q` | Quadratic Bezier curve | Sampled smoothly along the curve for hand tracking |
| `Z` / `z` | Close path | Returns smoothly to subpath origin |

### Authoring Clean SVGs for Hema
When an AI agent generates an SVG to pass to `hema doodle --svg`:
1. **Use `<path d="...">` elements.** Convert `<circle>`, `<rect>`, or `<polygon>` shapes into `<path>` elements (for example using cubic `C` curves for circles/ellipses and `M/L/Z` for polygons) so every stroke is animated sequentially by the hand.
2. **Use `stroke` hex colors on each `<path>`** (for example `stroke="#1d4ed8"` or `stroke="#dc2626"`). Hema respects per-path colors and falls back to crisp studio ink when omitted.
3. **Order `<path>` elements in natural drawing order:** outer silhouette first, internal details second, highlights/accents last. That makes the hand animation feel like a real human illustrator.
4. **Coordinate space:** Author inside a `viewBox="0 0 800 500"` or `0 0 1000 600` canvas. Hema automatically scales and centers the SVG into the whiteboard stage beneath the title banner.
5. **Avoid giant filled blobs:** Whiteboard doodles look sharpest as clean line-art strokes (`fill="none"`, `stroke-width="3"` to `"5"`).

## 3. Built-in Procedural Curve Illustrations

When running `hema doodle` without `--svg`, Hema includes built-in smooth multi-point spline generators:
- **Mountain Range (`append_doodle_mountain_range`):** Layered ridgelines, snow-cap contours, and organic horizon curves.
- **DNA Double Helix (`append_doodle_dna_helix`):** Intertwined sinusoidal sugar-phosphate backbones with base-pair rungs.

## 4. Hand Presets & Custom Hand Assets

Hema loads transparent studio hand PNGs from `assets/hands/` and anchors the exact pen/marker tip pixel directly to the live curve endpoint `(x, y)` on every frame:
- **Right-hand mode (default):** Draws from bottom-right toward the pen tip.
- **Left-hand mode (`--left-hand`):** Mirrors the hand sprite horizontally (`hema_draw_doodle_hand_png_ex(..., flip_x=1)`) and mirrors the pen-tip anchor offset automatically so the tip stays locked to the ink stroke.

## 5. Pencil Audio Foley

Pencil scratch audio is synthesized at 48 kHz only while the pen is actively touching the board (silent during air-travel hops between strokes) and normalized to a subtle, non-fatiguing level (`audio_rms ~ 0.055`).


## 6. Raster Image-to-Doodle (`--image` for PNG, JPG, WebP, BMP)

You do not need an SVG to create a whiteboard doodle. Hema v0.5.0 natively loads any raster PNG, JPG, WebP, or BMP via `gdk-pixbuf-2.0` and converts it into a smooth studio-hand whiteboard animation:

```bash
# Default two-pass mode: sketch ink outlines -> diagonal color-reveal wash
hema doodle --image examples/rocket_launch.jpg ./rocket_doodle.mp4 --title "IMAGE TO DOODLE"

# Pure black-and-white whiteboard sketch (skip the color reveal)
hema doodle --image examples/rocket_launch.jpg ./rocket_outline.mp4 --outline-only --title "SKETCH MODE"

# Left-handed studio artist
hema doodle --image ./logo.png ./logo_left.mp4 --left-hand --title "OUR ARCHITECTURE"
```

### How the Native Raster Pipeline Works
1. **White-Background Alpha Keying:** Near-white backgrounds (`RGB > 236` with low saturation) fade cleanly to transparent so the color reveal blends directly onto Hema's `#F9FAFC` whiteboard grid with no rectangular box seam.
2. **Canny Edge Extraction + Contour Chaining:** The image is analyzed at up to `520px` width using 3x3 Gaussian blur, Sobel gradients, non-maximum suppression, hysteresis thresholding, 8-connected contour tracing, and Ramer-Douglas-Peucker simplification (`epsilon = 1.65px`).
3. **Nearest-Neighbor Artist Ordering:** The top structural contours are chained by nearest endpoint so the studio hand flows smoothly across the artwork instead of jumping erratically.
4. **Two-Pass Reveal:** First the hand sketches the smooth cubic-Bezier dark ink contours with velocity-coupled pencil foley. Then (unless `--outline-only` is passed) a smooth diagonal brush sweep reveals the original full-color artwork underneath while softening the traced ink lines into the finished illustration.

### Best Practices for AI-Generated Raster Inputs
- Ask your image generator for **clean dark outlines + flat or editorial color fills on a solid pure white background (`#FFFFFF`)** with generous margin and no watermark.
- High-contrast logos, technical diagrams, product icons, and editorial illustrations trace cleanly with zero manual prep.


## Narrated Doodle Explainers & Infinite Camera Canvas (Hema v1.2.0)

Hema natively produces narrated whiteboard doodle explainers (short 45-second pieces up to 7-to-30+ minute deep dives) with **zero Chromium, zero FFmpeg, and zero external background-removal tools**:

1. **White-Background Alpha Keying Prompt Recipe:**
   - Generate flat-vector or editorial whiteboard illustrations with **crisp bold dark ink outlines and vibrant color fills on a solid pure white `#FFFFFF` background** (no background texture, no text, generous white margins).
   - Hema's `raster_open` automatically traces the ink contours for stroke-by-stroke studio-hand drawing AND keys out near-white pixels (`RGB > 236`, low saturation) to transparent so `raster_draw_color_reveal` washes full color seamlessly onto the `#F9FAFC` whiteboard grid.
2. **Voiceover-First Timing Workflow:**
   - Generate spoken narration WAV(s) first (split scripts > 5 minutes into segments and concatenate cleanly with Python's `wave` module).
   - Run a lightweight RMS silence detector on the WAV to get exact pause timestamps so every board transition, camera pan, and color wash lands directly on the narrator's phrasing.
   - Hema's native `hema_audio_write_mixed_to_encoder` mixes the voiceover WAV with 48 kHz velocity-coupled marker foley and diagonal brush whooshes in pure C.
3. **CLI Commands:**
   - Fixed 3-board hybrid explainer (dry-erase wipe + color wash + finale):
     `./dist/hema doodle --explainer-json <explainer.json> <output.mp4>`
   - **Infinite Camera Canvas** (unlimited world-space nodes, smooth cubic pan/zoom, connector arrows, revisiting earlier drawings, and full-map overview zoom-out):
     `./dist/hema doodle --canvas-json <canvas.json> <output.mp4>`
4. **Long-Form Performance Guidance:**
   - Use `"fps": 30` for long-form whiteboard explainers (7 to 30+ minutes). Measured single-thread benchmark: `401s` (`6m 41s`, `12,030 frames` @ `1920x1080 @ 30fps`) renders in `420.7s` (`~1.05x` real-time) with `0` decode errors thanks to O(1) camera frustum culling.

5. **Living Doodle Actors (`"dynamic": true`, Hema v1.3.0):**
   - Any `InfiniteCanvasNode` can set `"dynamic": true` and attach an `"actors": [...]` array of deterministic mathematical motion behaviors rendered in world space with subtle 12 fps hand-drawn flipbook boil jitter:
     - `linear_stream` (particles flowing along `(x0, y0) -> (x1, y1)` with sine wave shimmer)
     - `radial_burst` (inward-colliding protons + expanding shockwaves + outward radiating pulses)
     - `random_walk` (seeded pinball bounce path with fading zigzag trail and collision flashes)
     - `orbit_loop` (closed elliptical/convection loops with rising/sinking color shifts)
     - `buoyant_rise` (floating bubbles/particles with horizontal sine-sway and specular highlights)
     - `hand_ticker` (rotating stopwatch/gauge needle)
   - Set `"start_after_reveal": true` so each illustration sketches, sweeps into full color, and then seamlessly comes alive.
