# Demo 08: App Commercial & 3D Diorama Showcase (`Hema`)

1:1 programmatic replication of Prompt Motion Reference 08 (`@gabrielbuzziv`, `gabrielbuzziv-4ff0c6`), rebranded from `Enxovaly` to **Hema** (`hema.studio`) and rendered natively in **Hema v1.0.5** (Blood + Cairo/Pango + `gdk-pixbuf` + FFmpeg C FFI, zero Chromium).

## What This Demo Tests

Tests Hema v1.0.5's new raster compositing pipeline across commercial app-marketing motion design:
- **Rounded-Corner Product Photography (`draw_image_ex` with `corner_radius=28.0`):** Real flat-lay baby-clothes studio photography composited cleanly with live AI scanning bounding boxes, a moving scan bar, and cropped mini thumbnails inside 2x2 age-bucket cards (`RN`, `3m`, `6m`, `9m`).
- **3D Isometric Room Crossfade (`draw_image_ex` with `blend_mode=1` `MULTIPLY`):** Crossfades two 3D Blender-style isometric nursery dioramas (empty -> furnished) straight onto the lavender studio backdrop with zero rectangular borders, paired with a live `0% -> 92%` circular progress ring (`draw_arc`).
- **Vector UI + Motion Graphics:** Tilted scrolling royal-purple isometric icon grid, elevated lavender-white feature cards, sleek iPhone mockup with connected violet data-pulse paths, and final `Hema` brand lockup.

## Render Telemetry & File Size Comparison

| Metric | Original (`@gabrielbuzziv`) | Hema v1.0.5 (`demo.mp4`) | Delta |
|---|---|---|---|
| Resolution & FPS | `1920x1080 @ 30fps` | `1920x1080 @ 60fps` | **2x frame rate** |
| Duration | `15.06s` (452 frames) | `15.00s` (900 frames) | Exact match |
| File Size | `5.36 MB` (`5,360,486 B`) | **`3.25 MB`** (`3,409,953 B`) | **39% smaller** |
| Render Time | N/A | **`31.39s`** (`28.7 fps` avg) | Native CPU |
| Audio | AAC original | Original AAC audio track | Exact sync |

## Reproduce

```bash
./dist/hema compose demos/08-app-commercial-reel/film.json demos/08-app-commercial-reel/demo.mp4
```
