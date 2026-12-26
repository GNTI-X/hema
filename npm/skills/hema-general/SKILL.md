---
name: hema-general
description: Core Hema v2.0.0 native Blood+C99 video engine architecture, strict MIT/BSD/Apache license rules (zero Chromium, zero FFmpeg, zero GPL), CLI router, self-extension protocol, and mandatory 0-error bitstream + visual QA gate. Use whenever building, extending, debugging, or auditing Hema renders.
---
# Hema General - Core Engine & Governance

Use this skill as the foundation before extending Hema or routing between `hema-doodle` and `hema-launch`.

## Strict License & Dependency Policy

- **Allowed (Permissive / LGPL Dynamic Only):** Blood (`v0.0.23`), C99, Cairo/Pango/GDK-Pixbuf/librsvg (LGPL-2.1/MPL dynamic), HarfBuzz/Fontconfig (MIT), Cisco `libopenh264` (BSD-2-Clause), VisualOn `libvo-aacenc` (Apache-2.0), Hema pure-C ISO-BMFF MP4 muxer (MIT), pure-C WAV/PCM loader & audio mixer (MIT), `pthread`.
- **Permanently Banned in Hema Core:** FFmpeg (`libav*`), `libx264`/`libx265`, any GPL/AGPL library, and Chromium/Electron/Playwright/Puppeteer.

## Build, Self-Extension & Mandatory QA Gate

- **Build Command:** `blood build app.main --release -o dist/hema`
- **Self-Extension Rule:** When a visual or physics primitive is missing, add it cleanly in `pkg/media_ffi/csrc/` (C99/Cairo) + `pkg/media_ffi/src/media_ffi.blood` (FFI) + `pkg/core/src/` (Blood).
- **Mandatory QA Gate (Every Render):**
  1. Run a 0-error full bitstream decode audit (`ffmpeg -v error -i <out.mp4> -f null -` as an external verifier only).
  2. Extract a multi-frame contact sheet and visually inspect it before delivering any MP4.
