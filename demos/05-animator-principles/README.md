# Demo 05: Animator Principles Reel (1:1 Replication of `@himanshutwtxs`)

## Benchmark & Render Telemetry
- **Target Reference:** `himanshutwtxs-5f4b43` (`1920x1080 @ 30fps`, `15.06s`)
- **Hema Output:** `demo.mp4` (`1920x1080 @ 60fps` upgraded from 30fps, `900 frames`, `15.0s`, AAC 48 kHz audio synced)
- **Wall-Clock Render Time:** **24.43 seconds** (~36.8 fps native Blood + Cairo + libx264, zero Chromium)
- **Automated Critic Score:** `PASS (100/100, warnings=0)`

## Reproduce
```bash
./dist/hema compose demos/05-animator-principles/film.json \
  --audio <track.mp4> \
  demos/05-animator-principles/demo.mp4
```

## Frame-by-Frame Scene Anatomy (7 Scenes, 15.0s)
| Scene | Time | Module | Visual Mechanics |
| :--- | :--- | :--- | :--- |
| 1 | `0.0s - 2.0s` | `onion_skin_bounce` | Light studio onion-skin cobalt bounce leaving 22 translucent circular trail rings with `slow in, slow out` and `squash!` annotations. |
| 2 | `2.0s - 3.8s` | `hero_centered` | Clean `I MAKE THINGS / MOVE.` lockup with `stagger: 45ms` caption. |
| 3 | `3.8s - 6.0s` | `stretch_snap_grid` | Pitch-black elastic cobalt `STRETCH` (volume-preserving `sx` / `1/sx` scaling) snapping into crimson `SNAP` locked on a red 3x3 hairline grid (`no ease. on purpose.`). |
| 4 | `6.0s - 8.6s` | `easing_curve_explainer` | Live `position` vs `time` graph transitioning from crossed-out `linear = robotic` into smooth cobalt S-curve `ease in-out`, paired with ghost onion-skin spacing squares below. |
| 5 | `8.6s - 11.0s` | `follow_through_whip` | Pitch-black 28x16 reactive dot grid where a 26-segment tapering electric-blue comet whip lights up nearby dots in vermilion red (`follow-through`). |
| 6 | `11.0s - 13.2s` | `radial_progress_dial` | Precision dual-arc radial dial counting `0% -> 100%` with orbiting markers, collapsing into an `anticipation` squash pill. |
| 7 | `13.2s - 15.0s` | `hero_centered` | Clean `MOTION DESIGNER / HEMA.` closing lockup (`open to new projects`). |
