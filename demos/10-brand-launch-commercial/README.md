# Demo 10: Brand Launch Commercial (`brand_launch_commercial`)

- **Reference:** Ref 15 (`@thismacapital`, `thismacapital-dfba20`)
- **Rebranded Product:** `Hema` (`hema.studio`)
- **Module:** `brand_launch_commercial` (Module #51 in `pkg/core/src/composer.blood`)
- **Resolution / FPS / Duration:** `1920x1080 @ 60fps`, `15.0s` (`900 frames`)
- **Render Time:** `33.62s` (`33,615 ms`, ~26.8 FPS render throughput on CPU, zero Chromium)
- **Output Size:** `3.7 MB` vs `5.1 MB` original (`27%` lighter)
- **Audio:** Pure-Blood 48 kHz studio synth (`audio_rms=0.16`, zero external audio dependencies)

## Beat Breakdown (1:1 Frame Distillation)
1. **0.00s - 1.95s (Boarding Pass Hero):** Ice-white studio canvas, staggered bold headline (`Book / your / flight.`), tilted `-6.6 deg` perforated boarding pass card with vertical barcode, rolling destination slot (`ITE -> DXB -> MRU`), and an impact-scaled `BOOKED` stamp slam at `1.10s`.
2. **1.95s - 3.95s (Azure Orbit Kinetic Type):** Full-bleed azure backdrop with layered soft radial glow, dotted orbital flight paths, flying geometric paper airplane (`fill_quad`), `That's it.` scale-pop, and `We handle [the rest.]` white pill reveal.
3. **3.95s - 4.70s (Iris Wipe & Suitcase Drop):** Concentric circular white iris wipe revealing a vector 4-wheel rolling suitcase with sky-blue strap and `HMA` luggage tag bouncing onto expanding elliptical floor ripple rings.
4. **4.70s - 9.05s (Automated 6-Step Checklist Stack):** Single-line header (`Everything is already moving.`) with hand-drawn cyan underline, frosted floating status cards cycling through 6 onboarding milestones (`Residence permit` through `All set. 6/6`), and 6-dot progress bar.
5. **9.05s - 12.25s (Destination Panoramas):** Three rapid `1.07s` full-bleed photographic panoramas (`assets/mauritius.jpg`, `assets/dubai.jpg`, `assets/paraguay.jpg`) composited natively via `hema_load_image` + `hema_draw_image_ex` with Ken Burns zoom, stepped gradient scrims, monospace GPS telemetry, huge white display titles, and diagonal azure slash wipes.
6. **12.25s - 15.00s (Brand Finale):** Contracting concentric azure circle morphing into the `Hema` circular emblem, bold italic wordmark, split-color tagline, 3 destination pills, and `hema.studio`.

## Reproduce
```bash
./dist/hema compose demos/10-brand-launch-commercial/film.json "" demos/10-brand-launch-commercial/demo.mp4
```
