# Hema v0.5.0: AI Agent Operator Guide

Hema is a native, zero-Chromium, zero-FFmpeg, zero-GPL programmatic video and motion-graphics engine written in Blood with direct C FFI bindings to Cairo, Pango, Fontconfig, `librsvg`, `gdk-pixbuf-2.0`, Cisco `libopenh264` (BSD-2-Clause), VisualOn `libvo-aacenc` (Apache-2.0), a pure-C MIT ISO-BMFF MP4 muxer/demuxer, and a 48 kHz pure-Blood Audio DSP mixer.

This guide is written for AI agents operating the `hema` CLI to produce broadcast-ready 16:9 and 9:16 videos, product launches, live news clips, B-roll captioned shorts, and smooth Bezier whiteboard doodles.

## 1. Golden Workflow for Agents

Never hand-edit raw coordinates or ship an unverified render. Follow this five-step loop on every video job:

1. **Select a template** using the routing table below, or run `hema template list`.
2. **Clone the template JSON** into a working config file:
   ```bash
   hema template clone glass ./job_launch.json
   ```
3. **Populate the JSON fields** with the user's copy, brand, metrics, or captions. Keep headlines and labels within the field budgets in `TEMPLATES_REFERENCE.md`.
4. **Run Hema Doctor (with `--fix` if needed)** before rendering:
   ```bash
   hema doctor --fix glass ./job_launch.json
   hema doctor all
   ```
   Do not render if `collisions > 0`, `align_drifts > 0`, or `safe_zone_clips > 0`.
5. **Render and visually verify** with a 3x2 ffmpeg contact sheet:
   ```bash
   hema glass ./job_launch.json ./output.mp4 --threads 0
   ffmpeg -y -i ./output.mp4 -vf "fps=0.6,scale=640:-1,tile=3x2" -frames:v 1 ./qa_sheet.png
   ```
   Inspect `qa_sheet.png` before delivering the final MP4.

## 2. Template Routing Table

| User Request | Command | Aspect / FPS | When to Use |
| :--- | :--- | :--- | :--- |
| Modern SaaS / AI / Apple-style product launch | `hema glass` | 1920x1080 @ 60fps | Frosted liquid-glass panels over animated aurora gradients, code window, 2-column metrics, CTA outro |
| High-energy agency showreel / launch sizzle | `hema showreel` | 1920x1080 @ 60fps | 128 BPM kinetic typography, squash-and-stretch physics, 3D wireframe projection, Swiss ticker |
| YouTube Shorts / TikTok / Reels editorial | `hema short` | 1080x1920 @ 60fps | Editorial off-white grid, serif/sans kinetic hooks, highlighter impact, dashed quote box, tactile 3D CTA |
| Whiteboard explainer / sketch / diagram | `hema doodle` | 1920x1080 @ 60fps | Real studio hand drawing smooth Bezier curves, preset scenes, custom `.svg` paths, or raster `.png`/`.jpg`/`.webp` images (with color reveal or `--outline-only`) |
| Real footage + word-synced captions + HUD | `hema broll <in.mp4>` | 1920x1080 @ 60fps | Live MP4 decoding with frosted liquid-glass top HUD and karaoke-style word-highlighted bottom captions |
| Automated live news bulletin / ticker | `hema news` | 1920x1080 @ 60fps | Fast-turnaround breaking news lower-thirds, chyron, and headline cards with layout overrides |

## 3. Complete CLI Reference

```bash
# Version, self-discovery guides, and drop-in skill
hema --version
hema guide [list|agent|templates|doodle|doctor]
hema skill [print|install <dir>]

# Template discovery and cloning
hema template list
hema template clone <glass|showreel|short|doodle|broll|news> <out.json>

# Rendering commands
hema glass [config.json] [out.mp4] [--threads N]
hema showreel [config.json] [out.mp4] [--otio out.otio] [--threads N]
hema short [config.json] [out.mp4] [--otio out.otio]
hema broll <input.mp4> [config.json] [out.mp4] [--threads N]
hema doodle [doodle.json] [out.mp4] [--otio out.otio]
hema doodle --svg <drawing.svg> [out.mp4] [--left-hand] [--title "HEADING"]
hema doodle --image <photo.png|jpg|webp> [out.mp4] [--outline-only] [--left-hand] [--title "HEADING"]
hema news [payload.json] [out.mp4] [--headline-dy N] [--logo-dx N] [--otio out.otio]
hema launch <apple_keynote|google_kinetic|dark_saas_studio|editorial_minimal> [brief.json] [out.mp4]

# Quality gates and diagnostics
hema doctor <all|glass|showreel|short|doodle>
hema doctor --fix glass <config.json>
hema audit <showreel|short|doodle|launch>

# Migration / Interop
hema import-html <input.html> <out.hema.json> [--render out.mp4]
hema import-remotion <input.tsx> <out.hema.json> [--render out.mp4]
```

## 4. Bundled Studio Font Presets

Hema bundles 16 studio font files under `assets/fonts/` and auto-registers them through Fontconfig at startup. Always reference fonts using their `@alias` tokens so text renders identically on every Linux machine:

| Alias | Typeface & Weight | Best Role |
| :--- | :--- | :--- |
| `@display` | Inter Display Black | Hero headlines, big metric numbers, CTA brand marks |
| `@display-bold` | Inter Display Bold | Secondary impact headlines |
| `@syne` | Syne Bold | Avant-garde editorial headers |
| `@grotesk` | Space Grotesk Bold | Subheads, buttons, bullets, kinetic captions |
| `@grotesk-reg` | Space Grotesk Regular | Clean editorial intro lines |
| `@ui` | Plus Jakarta Sans Bold | UI labels, window headers |
| `@ui-reg` | Plus Jakarta Sans Regular | Body copy and subheadlines |
| `@serif` | Playfair Display Bold Italic | Editorial contrast words, pull quotes, handles |
| `@serif-bold` | Playfair Display Bold | Formal editorial headlines |
| `@mono` | Roboto Mono Bold | Eyebrow pills, HUD readouts, timestamps, code |
| `@mono-reg` | Roboto Mono Regular | Secondary technical captions |
| `@hand` | Caveat Bold | Whiteboard doodle handwriting labels |

All text in Hema is rendered through pure vector outline fills (`pango_cairo_layout_path` + `cairo_fill`) with optical sub-pixel centering (`draw_text_centered`). Do not rely on system fonts like Arial or Helvetica.

## 5. Performance & Multi-Threaded Encoding

Hema uses a 4-slot `pthread` ring buffer inside `hema_encoder.c` so frame rendering (Cairo/Pango/blur) and H.264 encoding (`libopenh264`) run concurrently on separate threads.

- Pass `--threads 0` (default) to auto-detect available CPU cores.
- Pass `--threads N` (for example `--threads 4`) when running multiple parallel Hema render workers on a shared server so workers do not oversubscribe cores.
- **Measured 1080p60 benchmarks:**
  - `hema broll` (480 frames, 8.0s, live MP4 decode + glass HUD + captions): ~10.8s
  - `hema doodle --svg` (702 frames, 11.7s, multi-path Bezier SVG + studio hand): ~22.0s
  - `hema doodle --image` (1,370 frames, 22.8s, Canny contour trace + diagonal color reveal): ~44.5s
  - `hema glass` (600 frames, 10.0s, live 2-pass backdrop blur per frame): ~62.8s

## 6. Anti-AI-Slop Rules Enforced by Hema

Hema rejects generic AI video slop at both the template and Critic Gate layers:
- No generic 3-card feature grids with identical icon boxes.
- No buzzword-stuffed headlines (`"Revolutionize"`, `"Unleash"`, `"Game-Changing"`, `"Next-Gen Synergy"`).
- No clipped safe zones, uncentered text, or overlapping labels (`hema doctor` enforces `0` collisions and `< 1.0px` alignment drift).
- No silent videos: every template mixes procedural 48 kHz audio (subtle pencil foley for doodles, bass hits/whooshes/beds for launches and B-roll) normalized to target RMS.

## 7. Troubleshooting & Recovery

- **Binary not found:** Run `blood build app.main --release -o dist/hema` from the `hema/` directory (requires `blood` in `PATH`).
- **Doctor reports a collision after editing JSON:** Run `hema doctor --fix glass your_config.json` or shorten the offending headline/metric value so it stays on one or two clean lines.
- **Fonts look generic:** Verify `assets/fonts/` exists relative to the working directory when invoking `hema`. Run `hema` from the `hema/` project root so Fontconfig discovers `assets/fonts/` and `assets/hands/`.
- **B-roll input fails to open:** Confirm the input file is a valid H.264 `.mp4`/`.mov` with an ISO-BMFF container and video track supported by `hema_video_reader.c` (`libopenh264`).
