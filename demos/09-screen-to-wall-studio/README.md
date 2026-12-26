# Demo 09: Screen-to-Wall Photo Studio (`hema.`)

1:1 programmatic replication of Prompt Motion Reference 05 (`@twoclipping`, `twoclipping-221cab`), rebranded from `develop.` to **`hema.`** (`from screen to wall.`) and rendered natively in **Hema v1.0.5** (Blood + Cairo/Pango + `gdk-pixbuf` + FFmpeg C FFI, zero Chromium).

## What This Demo Showcases

This is Hema's **50th composable module** (`screen_to_wall_studio`), combining full-bleed photography, live relighting crossfades, glassmorphic iOS/macOS UI, and interactive cursor choreography in a single 29-second square film:
- **Morph UI Intro (`0.0-4.8s`):** `hema.` -> black `Develop` pill button -> cursor click -> circular portal morphing into a rounded square (`plate_door.jpg`).
- **3x3 Gallery Grid -> Full-Bleed Zoom (`4.8-8.4s`):** 9 rounded photo tiles pop out symmetrically before the stone arch photo (`plate_arch.jpg`) expands to full `1440x1440`.
- **Live "Golden hour" Relight Slider (`8.4-15.6s`):** Frosted glass toolbar morphs into a live `Golden hour` slider (`0 -> 91`), crossfading smoothly into `plate_arch_golden.jpg` with a warm sunset bloom.
- **iOS Lock Screen (`15.6-20.2s`):** Astronaut solar eclipse wallpaper (`plate_astronaut.jpg`) with translucent `9:41` clock and frosted `motion study 04 / made in hema` player pill.
- **Phone-to-Safari Drag & Print Configurator (`20.2-29.0s`):** iPhone pulls back over cobalt silk ribbons, the astronaut photo flies into a desktop Safari window, and zooms into the interactive `the print` configurator (live Oak -> Matte Black frame toggle, `50x70`, `$129`, `Order print`).

## Render Telemetry & File Size Comparison

| Metric | Original (`@twoclipping`) | Hema v1.0.5 (`demo.mp4`) | Delta |
|---|---|---|---|
| Resolution & FPS | `1440x1440 @ 60fps` | `1440x1440 @ 60fps` | Exact match |
| Duration | `29.08s` (1,745 frames) | `29.00s` (1,740 frames) | Exact match |
| File Size | `11.0 MB` | **`11.10 MB`** (`11,644,220 B`) | Matches original |
| Render Time | N/A | **`58.87s`** (`29.6 fps` avg) | Native CPU |
| Audio | AAC original | Original AAC audio track | Exact sync |

## Reproduce

```bash
./dist/hema compose demos/09-screen-to-wall-studio/film.json demos/09-screen-to-wall-studio/demo.mp4
```
