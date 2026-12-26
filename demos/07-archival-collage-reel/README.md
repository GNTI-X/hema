# Demo 07: Archival Engraving & Photo Cutout Collage Reel (`Hema`)

1:1 programmatic replication of Prompt Motion Reference 09 (`@LexnLin`, `lexnlin-038035`), rebranded to **Hema** and rendered natively in **Hema v1.0.5** (Blood + Cairo/Pango + `gdk-pixbuf` + FFmpeg C FFI, zero Chromium).

## Engine Gap Fixed in Hema v1.0.5

This demo directly closes Hema's raster image and cutout compositing gap by adding 4 native C/Blood primitives to `pkg/media_ffi/csrc/hema_canvas.c` and `pkg/media_ffi/src/media_ffi.blood`:
- `load_image(path)`: Universal raster image loader (`PNG`, `JPEG`, `WebP`, `BMP`, `TIFF` via `gdk-pixbuf`) converted to premultiplied `CAIRO_FORMAT_ARGB32` and cached across frames (`128` sprite slots).
- `draw_image_ex(surf, id, cx, cy, target_w, target_h, angle_rad, alpha, corner_radius, blend_mode)`: Center-anchored transform compositor with auto aspect-fit, bilinear filtering, rounded-rect/circle clipping, and Cairo blend modes (`OVER`, `MULTIPLY`, `SCREEN`, `OVERLAY`, `DARKEN`). Using `MULTIPLY` (`blend_mode=1`) makes white paper backgrounds on archival engravings 100% transparent automatically.
- `draw_image_radial_ring(surf, id, cx, cy, ring_radius, count, item_size, rot_offset, alpha, blend_mode)`: Single-call zoetrope / phenakistoscope radial ring compositor (powers the 12-horse spinning Muybridge ring).
- `draw_starburst(surf, cx, cy, outer_r, inner_r, rays, rot_rad, spread_progress, col)`: Organic tapered starburst mark with staggered ray reveal.

All 6 raster plates are passed via `items` in `film.json` (no engine recompile needed to swap artwork).

## Render Telemetry & File Size Comparison

| Metric | Original (`@LexnLin`) | Hema v1.0.5 (`demo.mp4`) | Delta |
|---|---|---|---|
| Resolution & FPS | `1080x1920 @ 60fps` | `1080x1920 @ 60fps` | Exact match |
| Duration | `14.53s` (871 frames) | `14.50s` (870 frames) | Exact match |
| File Size | `7.85 MB` (`7,851,390 B`) | **`4.53 MB`** (`4,747,486 B`) | **42% smaller** |
| Render Time | N/A | **`37.56s`** (`23.2 fps` avg) | Native CPU |
| Audio | AAC original | Original AAC audio track | Exact sync |

## Reproduce

```bash
./dist/hema compose demos/07-archival-collage-reel/film.json demos/07-archival-collage-reel/demo.mp4
```
