# Extending Hema (v1.1.0 Agent & Developer Self-Extension Guide)

Hema is built as a **self-expanding native motion-graphics engine**. Whenever a human or AI coding agent encounters a visual effect, layout, blend mode, or transition not yet supported, you extend Hema's C/Blood core directly, recompile `dist/hema` in ~10 seconds, and render 60fps MP4s with zero Chromium.

## Architecture at a Glance
| Layer | File(s) | Purpose |
| :--- | :--- | :--- |
| **1. C / Cairo / Pixbuf Primitives** | `pkg/media_ffi/csrc/hema_canvas.c` | Vector paths, typography (Pango/Fontconfig), arcs, morph shapes, quads, starbursts, and universal raster/cutout compositing (`gdk-pixbuf` -> Cairo ARGB32, `HEMA_MAX_SPRITES = 128`). |
| **2. In-Process Video & Audio I/O** | `pkg/media_ffi/csrc/hema_encoder.c`, `hema_audio_in.c`, `hema_video_in.c` | 100% zero-FFmpeg, zero-GPL in-process pipeline: Cisco OpenH264 (BSD-2-Clause), VisualOn AAC-LC (Apache-2.0), pure-C MIT ISO-BMFF MP4 muxer (`hema_mp4_muxer.h`), pure-C BT.709 BGRA->I420 converter, and pure-C WAV/PCM audio loader. |
| **3. Blood FFI Bridge** | `pkg/media_ffi/src/media_ffi.blood` | Exposes C primitives through `extern service NativeMedia` with ergonomic Blood wrappers. |
| **4. Composable Scene Modules** | `pkg/core/src/composer.blood` | **51 built-in modules** dispatched by `segments[].module` inside `draw_segment_module(...)`. |
| **5. Declarative Timelines** | `demos/*/film.json` | JSON timelines combining styles, modules, timing, raster assets, and audio sync. |

## Built-In Native C Primitives (v1.1.0)
Before adding a new C function, check whether these existing primitives already cover your scene:
- **Canvas & Transforms:** `clear`, `save`, `restore`, `translate`, `rotate`, `clip_rect`, `reset_clip`
- **Studio Gradients & Optical Bloom (v1.1.1):** `fill_rect_grad` (native Cairo linear gradient clipped to rounded rect), `fill_optical_glow` (5-stop cubic falloff silky radial glow, zero bullseye banding), `draw_text_glow` (2-pass separable Gaussian-blurred optical bloom around vector text)
- **Vector Geometry:** `fill_rect`, `stroke_rect`, `fill_circle`, `draw_line`, `draw_arc`, `draw_morph_shape`, `fill_quad`, `draw_starburst`
- **Typography:** `draw_text`, `draw_text_centered`, `draw_text_outlined`, `draw_text_scaled`, `draw_ring_text`, plus `draw_masked_text_centered` in `composer.blood`
- **Universal Raster & Cutout Compositing:**
  - `load_image(path)` -> cached `sprite_id` (PNG, JPEG, WebP, BMP, TIFF via `gdk-pixbuf` with full alpha channel)
  - `draw_image_ex(surf, sprite_id, cx, cy, w, h, angle_rad, alpha, corner_radius, blend_mode)` where `blend_mode` is `0=OVER`, `1=MULTIPLY`, `2=SCREEN`, `3=OVERLAY`, `4=DARKEN`
  - `draw_image_radial_ring(surf, sprite_id, cx, cy, radius, count, item_size, rot_offset, alpha)` for zoetrope rings

## Complete `ComposeFilmSpec` JSON Schema
Include all fields below so Blood's strict JSON parser succeeds on the first try:
```json
{
  "title": "Demo Title",
  "brand": "Hema",
  "version": "v1.1.0",
  "style": "swiss_grid",
  "width": 1920,
  "height": 1080,
  "fps": 60,
  "bpm": 120.0,
  "fade_in_s": 0.0,
  "fade_out_s": 0.12,
  "show_hud": false,
  "cta": "hema.studio",
  "segments": [
    {
      "module": "brand_launch_commercial",
      "style": "swiss_grid",
      "duration_s": 15.0,
      "transition": "cut",
      "kicker": "EYEBROW",
      "headline": "Main Headline",
      "subheadline": "Subtitle",
      "badge": "BADGE",
      "items": ["demos/my-demo/assets/hero.jpg"],
      "metric_num": 6,
      "metric_label": "items",
      "code_line1": "",
      "code_line2": "",
      "accent_hex": "#0B8AE6",
      "elements": []
    }
  ]
}
```

## 5-Step Self-Extension Workflow
1. **Distill:** `python3 scripts/distill_reference.py reference.mp4 /tmp/ref_board.png` and inspect every beat visually.
2. **Extend C (if needed):** Add a `hema_*` function to `pkg/media_ffi/csrc/hema_canvas.c`, validate `handle` against `g_surfaces[handle].in_use`, wrap Cairo state changes in `cairo_save`/`cairo_restore`, and bind it in `pkg/media_ffi/src/media_ffi.blood`.
3. **Add Module:** Add a `} else if m == "my_module" {` branch in `pkg/core/src/composer.blood` right before `} else { // Default: "hero_split"`.
4. **Compile & Render:**
   ```bash
   blood build app.main --release -o dist/hema
   ./dist/hema compose demos/my-demo/film.json "" demos/my-demo/demo.mp4
   ```
5. **Visual QA:** `python3 scripts/qa_side_by_side.py reference.mp4 demos/my-demo/demo.mp4 demos/my-demo/side_by_side.png` and inspect before shipping.

## Codec & Zero-FFmpeg Architecture
Hema is strictly zero-FFmpeg, zero-GPL, and zero-Chromium. `pkg/media_ffi/csrc/hema_encoder.c` and `hema_video_reader.c` encode and decode H.264/AAC MP4s entirely in-process using Cisco `libopenh264` (BSD-2-Clause), VisualOn `libvo-aacenc` (Apache-2.0), and Hema's pure-C MIT ISO-BMFF muxer/demuxer (`hema_mp4_muxer.h`). The encoder remains cleanly isolated behind 4 functions (`open_encoder`, `write_video_frame`, `write_audio_frames`, `close_encoder`) so platform hardware encoders (VideoToolbox / VA-API / Media Foundation) can be plugged in if desired.
