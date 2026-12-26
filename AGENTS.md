# AGENTS.md — Hema Autonomous Video & Self-Extension Protocol

You are operating inside **Hema (`hema` v1.1.0)**, a zero-Chromium, native programmatic motion-graphics engine written in **Blood (`v0.0.23`)** + **C FFI** (Cairo, Pango, Fontconfig, `librsvg`, `gdk-pixbuf-2.0`, zero-FFmpeg / zero-GPL media pipeline (Cisco OpenH264 BSD-2 + VisualOn AAC-LC Apache-2 + custom MIT ISO-BMFF MP4 muxer), `pthread`) + pure-Blood 48 kHz Audio DSP.

Your job when given a reference video or creative brief is **not** to settle for a generic template. If Hema lacks a visual primitive or motion module needed to replicate the target 1:1, **extend Hema directly**, recompile `dist/hema` (~8–10s), render, and visually verify side-by-side.

## 1. Repository Map
| Path | Role |
| :--- | :--- |
| `pkg/media_ffi/csrc/hema_canvas.c` | Low-level C / Cairo / Pango / `gdk-pixbuf` drawing & raster compositing primitives (`HEMA_MAX_SPRITES = 128`). |
| `pkg/media_ffi/src/media_ffi.blood` | Blood FFI declarations (`extern service NativeMedia`) + thin `pub fn` wrappers. |
| `pkg/core/src/composer.blood` | 51 composable scene modules dispatched in `draw_segment_module(...)` + MP4 render loop. |
| `pkg/core/src/audio_dsp.blood` | Pure-Blood 48 kHz stereo audio synthesizer & LUFS normalizer. |
| `scripts/distill_reference.py` | Extracts a labeled 16-frame storyboard + `ffprobe` telemetry from any reference MP4. |
| `scripts/qa_side_by_side.py` | Generates a labeled `side_by_side.png` comparing reference vs. Hema render. |
| `demos/` | Verified open-source 1:1 reference replications (`demo.mp4`, `film.json`, `side_by_side.png`, `README.md`, `assets/`). |
| `EXTENDING_HEMA.md` | Full C/Blood extension reference, primitive catalog, and JSON schema. |

## 2. The Mandatory 5-Step Autonomous Loop
1. **Distill Frame-by-Frame (Never Guess from a Thumbnail):**
   ```bash
   python3 scripts/distill_reference.py reference.mp4 /tmp/ref_storyboard.png
   ```
   Visually inspect `/tmp/ref_storyboard.png`. Write down exact beat timestamps, hex palette, typography weights, layout coordinates, and motion physics.
2. **Gap-Check Against Existing Primitives:**
   Check `pkg/media_ffi/src/media_ffi.blood` and `EXTENDING_HEMA.md`. Hema already includes vector shapes, rounded rects, arcs, quads, morph shapes, outlined/scaled/masked/ring text, and universal raster/cutout image compositing (`load_image`, `draw_image_ex` with blend modes `0..4`, `draw_image_radial_ring`, `draw_starburst`).
   - If a primitive is missing: add it to `pkg/media_ffi/csrc/hema_canvas.c` (guarded with `cairo_save`/`cairo_restore`), bind it in `pkg/media_ffi/src/media_ffi.blood`.
3. **Add a Composable Module in Blood:**
   Add a new `} else if m == "<module_name>" {` branch inside `draw_segment_module(...)` in `pkg/core/src/composer.blood` right before the final `} else { // Default: "hero_split"`.
   - Always replace third-party brand names with the user's product name (`Hema` / `HEMA` / `hema.studio` by default).
   - Keep `show_hud: false` by default for clean full-bleed framing.
4. **Compile & Render:**
   ```bash
   blood build app.main --release -o dist/hema
   # Syntax: ./dist/hema compose <film.json> <audio_path_or_empty_string> <output.mp4>
   ./dist/hema compose demos/<slug>/film.json "" demos/<slug>/demo.mp4
   ```
5. **Side-by-Side Visual QA (Mandatory Before Delivery):**
   ```bash
   python3 scripts/qa_side_by_side.py reference.mp4 demos/<slug>/demo.mp4 demos/<slug>/side_by_side.png
   ```
   Visually inspect `demos/<slug>/side_by_side.png`. Fix any unintended line wrapping, overlapping text, hard glow edges, or timing drift, then re-render and re-verify before archiving in `demos/` and updating `demos/README.md`.

## 3. Critical Blood & Cairo Gotchas
- **Exact CLI Arg Order:** `./dist/hema compose <film.json> <audio_path> <out_path>` (pass `""` for `<audio_path>` to use pure-Blood 48 kHz synth audio).
- **Complete `ComposeFilmSpec` JSON:** Include all fields (`title`, `brand`, `version`, `style`, `width`, `height`, `fps`, `bpm`, `fade_in_s`, `fade_out_s`, `show_hud`, `cta`, `segments` with `module`, `style`, `duration_s`, `transition`, `kicker`, `headline`, `subheadline`, `badge`, `items`, `metric_num`, `metric_label`, `code_line1`, `code_line2`, `accent_hex`, `elements`) or `std.json` will reject the file.
- **Exact Helper Names:** Use `media_ffi.save(surf)` / `media_ffi.restore(surf)` (not `save_state`), `media_ffi.draw_arc(..., 0.0, 6.283185, ...)` for stroked circles, `media_ffi.draw_text_scaled(surf, txt, font, cx, cy, sx, sy, col)`, and `cos_f64` / `sin_f64` (not `math_cos`).
- **Typography:** `@serif` resolves to italic in Pango; use `"DejaVu Serif ..."`, `"DejaVu Serif Bold ..."`, or `"DejaVu Serif Italic ..."` explicitly. Give wide text-box widths (`650-900px`) on large display words so Pango never hyphen-wraps them.
- **Blood Types & Overflow:** Annotate mutated locals explicitly (`let x: f64 = 0.0`). Never multiply `i32` by huge primes (Blood traps on signed integer overflow).

## 4. Strict Dependency & License Policy (Allowed vs. Banned)
Hema is **MIT-licensed** and must remain commercially unrestricted. Every agent extending Hema MUST obey these boundaries:
- **WHAT WE USE (Allowed):**
  - Core language: **Blood (`v0.0.23`)** + **C99 FFI** (`pkg/media_ffi/csrc/`).
  - Graphics & text: **Cairo / Pango / GDK-Pixbuf / librsvg** (LGPL-2.1/MPL, dynamically linked), **HarfBuzz / Fontconfig** (MIT).
  - Media encoding & muxing: **Cisco OpenH264** (`libopenh264`, BSD-2-Clause, always with `param.eSpsPpsIdStrategy = CONSTANT_ID`), **VisualOn AAC-LC** (`libvo-aacenc`, Apache-2.0), **Hema ISO-BMFF MP4 Muxer** (`hema_mp4_muxer.h`, MIT), pure-C BT.709 converter, and pure-C WAV/PCM loader (`hema_audio_in.c`).
- **WHAT WE DO NOT USE (Strictly Banned in Core Engine):**
  - **NO FFmpeg libraries** (`libavcodec`, `libavformat`, `libswscale`, `libswresample`, `libavutil`) linked into `dist/hema`.
  - **NO GPL / AGPL codecs or libraries** (`libx264`, `libx265`, `libfaac`, etc.).
  - **NO Chromium, Electron, Playwright, Puppeteer, or Node.js** in the render pipeline.
- **Verification Gate:** After any C/FFI change, verify with `readelf -d ./dist/hema | grep NEEDED` that zero `libav*` or `x264` libraries are linked, and run `scripts/qa_side_by_side.py` (which enforces a 0-error full bitstream decode check).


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
