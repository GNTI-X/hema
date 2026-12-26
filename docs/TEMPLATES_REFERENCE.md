# Hema v0.5.0: Templates & JSON Schema Reference

Use `hema template clone <name> <out.json>` to generate a clean starter payload for any template, edit only the content fields you need, and validate with `hema doctor`.

## 1. `glass` (16:9 Liquid Glass Product Launch)

**Command:** `hema glass [config.json] [out.mp4] [--threads N]`  
**Format:** `1920x1080`, `60 fps`, `10.0s` (600 frames)

### Beat Structure
1. **Beat 1 (0.0s - 3.0s):** Animated aurora mesh backdrop + frosted backdrop-blurred glass hero card, cyan eyebrow pill, bold display headline, clean subheadline.
2. **Beat 2 (3.0s - 6.2s):** Floating macOS-style frosted glass code workbench with syntax-highlighted 2-line snippet and 28-bar live animated equalizer waveform.
3. **Beat 3 (6.2s - 8.2s):** 2-column frosted glass metric cards (640x360px each) with spring slide-in.
4. **Beat 4 (8.2s - 10.0s):** Studio CTA outro with brand display wordmark, frosted glass CTA pill, and monospace URL.

### JSON Schema & Safe Character Budgets
```json
{
  "brand": "HEMA 0.4",
  "eyebrow": "INTRODUCING LIQUID GLASS",
  "headline": "Motion at Native Speed.",
  "subheadline": "Frosted backdrop blur, pure vector type, and zero Chromium.",
  "window_title": "hema-studio  /  render_pipeline.blood",
  "code_line_1": "let glass = hema.liquid_glass(blur: 24, sheen: 0.24)",
  "code_line_2": "hema.encode_async(threads: 0, fps: 60) // H.264 + AAC",
  "metric_1_val": "4.8x",
  "metric_1_label": "FASTER ASYNC ENCODING",
  "metric_2_val": "100/100",
  "metric_2_label": "HEMA DOCTOR VERIFIED",
  "cta_text": "START BUILDING",
  "cta_url": "hema.build",
  "width": 1920,
  "height": 1080,
  "fps": 60,
  "duration_s": 10.0
}
```

| Field | Recommended Max Length | Notes |
| :--- | :--- | :--- |
| `eyebrow` | 26 chars | Uppercase `@mono 16` inside a 420px pill |
| `headline` | 28 chars | `@display 86`; wraps cleanly up to 2 lines |
| `subheadline` | 72 chars | `@ui-reg 28`; single crisp line |
| `metric_1_val` / `metric_2_val` | 8 chars | `@display 96`; keep short (`"4.8x"`, `"100/100"`, `"<12ms"`) |
| `metric_1_label` / `metric_2_label` | 26 chars | Uppercase `@mono 20` |
| `cta_text` | 18 chars | Uppercase `@grotesk 26` inside 420px pill |

---

## 2. `broll` (16:9 Live B-Roll Compositor + Word-Synced Captions)

**Command:** `hema broll <input.mp4> [config.json] [out.mp4] [--threads N]`  
**Format:** `1920x1080`, `60 fps`, configurable `duration_s` (default `8.0s`)

### Features
- Decodes real H.264 `.mp4`/`.mov` footage frame-by-frame via pure-C99 ISO-BMFF + Cisco `libopenh264` (`hema_video_reader.c`).
- Composites a top-left frosted liquid-glass HUD badge (`hud_title` + `hud_subtitle`).
- Renders a bottom-center frosted liquid-glass caption pill displaying 3 words at a time with an animated cyan highlight pill tracking the exact active spoken word.

### JSON Schema
```json
{
  "hud_title": "LIVE B-ROLL COMPOSITOR",
  "hud_subtitle": "NATIVE OPENH264 DECODER + LIQUID GLASS HUD",
  "duration_s": 8.0,
  "width": 1920,
  "height": 1080,
  "fps": 60
}
```
When customizing word-level timestamps in Blood (`CaptionWord { text, start_s, end_s }`), keep each word window between `0.25s` and `0.85s` and group into 3-word chunks for maximum readability at 60fps.

---

## 3. `short` (9:16 Editorial Kinetic Short)

**Command:** `hema short [config.json] [out.mp4] [--otio out.otio]`  
**Format:** `1080x1920`, `60 fps`, `10.0s`

### Beat Structure
1. **Hook:** Sans-serif lead-in (`@grotesk-reg 54`) + high-contrast italic serif keyword (`@serif 116`) + 4-point editorial sparkle.
2. **Impact:** Sub-line + bold display word (`@display 110`) inside an animated highlighter bar.
3. **Selection Quote:** Dashed bounding box with animated mouse cursor click over an italic serif quote (`@serif 56`).
4. **3 Sparkle Bullets:** Clean left-aligned `@grotesk 42` value props (no card clutter).
5. **Tactile 3D CTA:** Layered offset button + italic serif handle.

### Safe Zone Rules
- Keep all text at least `48px` from left/right edges and `120px` from top/bottom edges to clear YouTube Shorts, Reels, and TikTok UI chrome.

---

## 4. `showreel` (16:9 128 BPM Swiss Kinetic Showreel)

**Command:** `hema showreel [config.json] [out.mp4] [--otio out.otio] [--threads N]`  
**Format:** `1920x1080`, `60 fps`, `12.0s`

### Beat Structure
- Beat-synced to 128 BPM (`0.46875s` per beat) with squash-and-stretch spring physics, wireframe selection boxes, chromatic-split impact typography, real-time 3D wireframe torus projection, and a Swiss diagonal kinetic ticker.

---

## 5. `doodle` (16:9 Smooth Bezier / SVG Whiteboard Doodle)

**Command:**
- Preset / JSON mode: `hema doodle [doodle.json] [out.mp4] [--otio out.otio]`
- SVG mode: `hema doodle --svg <drawing.svg> [out.mp4] [--left-hand] [--title "TITLE"]`
- Raster image mode (PNG/JPG/WebP): `hema doodle --image <file.png|jpg> [out.mp4] [--outline-only] [--left-hand] [--title "TITLE"]`

See `SVG_DOODLE_GUIDE.md` for full path command support, curve smoothness rules, and hand presets.

---

## 6. `news` (16:9 Live News Broadcast Template)

**Command:** `hema news [payload.json] [out.mp4] [--headline-dy N] [--logo-dx N] [--otio out.otio]`  
**Format:** `1920x1080`, `60 fps`

Designed for automated newsrooms: swap headlines, sub-tickers, and breaking-news banners via JSON and nudge vertical/horizontal placement directly from CLI flags without recompiling.
