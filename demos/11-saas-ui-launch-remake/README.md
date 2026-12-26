# Demo 11: SaaS UI Launch Remake (`saas_ui_launch_remake`)

- **Reference:** Ref 14 (`@notdwd`, `notdwd-c2037d`)
- **Rebranded Product:** `Hema` / `Hema Studio` (`hema.studio`)
- **Engine:** **Hema v1.1.0** (Zero Chromium, Zero FFmpeg, Zero GPL: Cisco OpenH264 BSD-2 + VisualOn AAC-LC Apache-2 + custom MIT ISO-BMFF MP4 muxer)
- **Module:** `saas_ui_launch_remake` (Module #52 in `pkg/core/src/composer.blood`)
- **Resolution / FPS / Duration:** `1920x1080 @ 60fps`, `12.0s` (`720 frames`)
- **Render Time:** `24.76s` (`24,759 ms`, ~29.1 FPS CPU throughput)
- **Output Size:** `3.4 MB` (0 decode errors across all 720 video frames + 48 kHz stereo AAC audio)

## 7-Beat Frame Distillation
1. **0.00s - 2.15s (Workspace Card Reveal & Cursor Click):** Ice-blue SaaS dashboard card with circular `HM` badge, `Hema` + `AI Engine` pill, project cards, and vector cursor gliding to click the badge with a blue ripple halo.
2. **2.15s - 3.65s (4-Color Orbiting App Tiles):** 4 rounded glossy color tiles expanding, orbiting, and collapsing around the central dark-navy `HM` app icon.
3. **3.65s - 5.20s (macOS Desktop & Frosted Prompt Bar):** Laptop screen rising with blueprint crosshair wallpaper, macOS top menu bar (`Mon Jun 22 9:41 AM`), and frosted glass prompt pill live-typing `"Make a launch video for my app|"`.
4. **5.20s - 7.35s (Editorial Doc & Floating Hero Card):** Clean documentation page with bold inline highlight (`frame for frame`) dimming softly as a rounded blue Hero Preview Card pops up with caption below.
5. **7.35s - 8.35s (Dual Stacked Module Cards):** Staggered spring-in of two horizontal gradient module cards (`Launch` and `Sound`).
6. **8.35s - 9.60s (Minimal White Emblem Breath):** Centered `HM` viewfinder badge gently breathing on pure white before the dark drop.
7. **9.60s - 12.00s (Pitch-Black Glowing Wordmark Finale):** Hard cut to obsidian black with stepped radial bloom, zooming `Hema Studio` wordmark, and `hema.studio` subtitle.

## Reproduce
```bash
./dist/hema compose demos/11-saas-ui-launch-remake/film.json "" demos/11-saas-ui-launch-remake/demo.mp4
```
