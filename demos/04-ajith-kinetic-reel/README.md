# Demo 04: Kinetic Halftone & Ribbon Reel (1:1 Replication of `@ajith_io`)

## Benchmark & Render Telemetry
- **Target Reference:** `ajith-io-b5626e` (`1920x1080 @ 60fps`, `15.06s`)
- **Hema Output:** `demo.mp4` (`1920x1080 @ 60fps`, `900 frames`, `15.0s`, AAC 48 kHz audio synced)
- **Wall-Clock Render Time:** **17.13 seconds** (~52.5 fps native Blood + Cairo + libx264, zero Chromium)
- **Automated Critic Score:** `PASS (100/100, warnings=0)`

## Reproduce
```bash
./dist/hema compose demos/04-ajith-kinetic-reel/film.json \
  --audio <track.mp4> \
  demos/04-ajith-kinetic-reel/demo.mp4
```

## Frame-by-Frame Scene Anatomy (7 Scenes, 15.0s)
| Scene | Time | Module | Visual Mechanics |
| :--- | :--- | :--- | :--- |
| 1 | `0.0s - 3.4s` | `orbital_dots_iris` | Pitch-black 1->4 orbiting vermilion dots, hard cut to vermilion `EVERY`, closing black circular iris around center vermilion dot. |
| 2 | `3.4s - 5.4s` | `morph_polygons` | Rotating geometric morphing shapes with wireframe construction rings. |
| 3 | `5.4s - 7.2s` | `dot_wave_halftone` | Warm ivory 30x16 micro-dot matrix with a diagonal vermilion halftone scale ripple sweeping left to right. |
| 4 | `7.2s - 9.1s` | `morph_3d_cloud` | 576-vertex 3D particle sphere and wireframe geometry morph. |
| 5 | `9.1s - 11.2s` | `ribbon_loop_trail` | Mustard-gold (`#E8C547`) canvas with a 4-layer concentric chromatic tube (black, vermilion, white, cobalt) tracing a parametric figure-8 loop. |
| 6 | `11.2s - 13.1s` | `concentric_ring_type` | Four counter-rotating concentric rings of curved typography orbiting a pulsing vermilion center dot. |
| 7 | `13.1s - 15.0s` | `serif_dot_outro` | Warm ivory editorial bold serif `Hema.` with vermilion period and spaced monospace credits. |
