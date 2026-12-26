# Demo 03: Kinetic 3D & Generative Reel (1:1 Replication of `@shneural`)

## Benchmark & Render Telemetry
- **Target Reference:** `shneural-2abdfa` (Part 1: Opus 5.5 Max 15.5s reel, `1920x1080 @ 60fps`)
- **Hema Output:** `demo.mp4` (`1920x1080 @ 60fps`, `930 frames`, `15.5s`, AAC 48 kHz audio synced)
- **Wall-Clock Render Time:** **13.45 seconds** (~69.2 fps, **faster than realtime** on 2 CPU cores, native Blood + Cairo + libx264, zero Chromium)
- **Automated Critic Score:** `PASS (100/100, warnings=0)`

## Reproduce
```bash
./dist/hema compose demos/03-kinetic-3d-reel/film.json \
  --audio <track.mp4> --audio-offset 0.5 \
  demos/03-kinetic-3d-reel/demo.mp4
```

## Frame-by-Frame Scene Anatomy (7 Scenes, 15.5s)
| Scene | Time | Module | Visual Mechanics |
| :--- | :--- | :--- | :--- |
| 1 | `0.0s - 2.2s` | `physics_bounce` | Pitch-black squash-and-stretch parabolic bounce with dotted arc trail and baseline impact rings. |
| 2 | `2.2s - 4.4s` | `figma_glitch_trio` | 3-beat flash: vermilion `EVERY`, pitch-black `FRAME` inside a blue Figma bounding box with 8 handles + `1098 x 312` pill, and cobalt `CODE` with 10-band RGB chromatic glitch slices. |
| 3 | `4.4s - 6.5s` | `generative_grid_morph` | 15x9 grid morphing from pulsing dots into cobalt/white `+` crosses and then tumbling red/blue/white rounded squares. |
| 4 | `6.5s - 8.9s` | `isometric_pillars_3d` | 12x12 painter's-algorithm 3D extruded isometric square columns undulating in a radial wave with a bouncing vermilion sphere on top. |
| 5 | `8.9s - 11.1s` | `kinetic_marquee_rows` | 7 full-bleed alternating opposite-scrolling cobalt/ivory marquee rows with a vermilion center hero row, snapping to white `MOTION` on pitch black. |
| 6 | `11.1s - 13.3s` | `particle_galaxy_3d` | 720 procedural 3D particles morphing smoothly from a Fibonacci sphere into a spinning 2-arm red/white/blue spiral galaxy. |
| 7 | `13.3s - 15.5s` | `claude_dot_outro` | Pitch-black masked baseline reveal of `HEMA.` with vermilion period and hairline editorial footer. |

## Missing Engine Primitives Discovered & Added (Agent Learning Notes)
1. **`hema_fill_quad` (`pkg/media_ffi/csrc/hema_canvas.c`):** 4-vertex filled polygon primitive enabling true 3-tone shaded 3D isometric cube faces (`top`, `left`, `right`) drawn back-to-front via painter's algorithm (`gy` outer loop, `gx` inner loop).
2. **Chromatic RGB Glitch via `clip_rect`:** Slicing the viewport into 10 horizontal `clip_rect` bands and drawing cyan (`-14px`), magenta (`+14px`), and white (`0px`) passes with per-slice sinusoidal jitter produces authentic horizontal RGB glitch without pixel-buffer shaders.
3. **Why It Renders Faster Than Realtime (69.2 fps):** Pure Blood vector math + direct Cairo path calls avoid DOM layout, CSS paint, headless browser IPC, and PNG frame serialization entirely.
