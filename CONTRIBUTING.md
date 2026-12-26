# Contributing to Hema

Thank you for contributing to **Hema**. Every contribution must preserve Hema's core guarantees: MIT/BSD/Apache license freedom, deterministic Full HD rendering, and clean visual and bitstream QA.

## Non-Negotiable Rules

1. **Strict License Freedom:** Never add FFmpeg (`libav*`), GPL/AGPL codecs (`libx264`, `libx265`), or headless browsers (Chromium, Playwright, Electron) to Hema core. All native dependencies must be MIT, BSD, ISC, Zlib, LGPL (dynamically linked where appropriate), or Apache-2.0.
2. **Zero-Error Bitstream Gate:** Every PR that touches rendering, muxing, decoding, or encoding must pass a full bitstream decode audit (`ffmpeg -v error -i <output.mp4> -f null -` with `0` errors) using external inspection tools.
3. **Visual QA Gate:** Visually inspect the auto-generated `2x3` QA contact sheet before submitting PRs that modify layouts, typography, transitions, or character rigs.
4. **Copy Hygiene:** Avoid em dashes and en dashes in built-in templates and demo scripts.

## Development Setup

```bash
# Install native MIT/BSD/Apache libraries and build release binary
./scripts/install.sh

# Or build directly with Blood
blood build app.main --release -o dist/hema
```

## Project Layout

- `app/src/main.blood`: CLI entry point (`news`, `broadcast`, `render`, etc.).
- `pkg/core/src/`: Core Blood scene graph, recipes, timeline, and audio DSP.
- `pkg/media_ffi/csrc/`: Native C99 rendering, OpenH264 encoding/decoding, ISO-BMFF muxer/demuxer, broadcast presets, transitions, and Anatomical FK characters.
- `assets/broadcast/`: Offline Natural Earth 110m Africa vector map (`africa_110m.json`).
- `skill/`: Modular `SKILL.md` agent guides.
- `npm/`: Node.js CLI wrapper (`@hema-studio/hema`).

## Submitting a Pull Request

1. Fork the repository and create a feature branch (`git checkout -b feat/your-feature`).
2. Keep changes focused and document any new JSON schema keys in `skill/hema-news/SKILL.md` or `EXTENDING_HEMA.md`.
3. Verify `blood build app.main --release -o dist/hema` compiles cleanly with zero errors.
4. Attach a rendered `2x3` QA contact sheet screenshot in your PR description for visual changes.
