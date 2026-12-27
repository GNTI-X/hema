# Hema

**Zero-Chromium, zero-FFmpeg, zero-GPL programmatic video, living whiteboard, 3D character, motion-graphics, product launch, and broadcast news engine written in [Blood](https://github.com/anomalyco/blood) and C99.**

[![License: MIT](https://img.shields.io/badge/License-MIT-166534.svg)](LICENSE)
[![Version](https://img.shields.io/badge/Version-3.4.2-0C0E12.svg)](CHANGELOG.md)
[![Stack](https://img.shields.io/badge/Stack-Blood%20%2B%20C99%20%2B%20Cairo-0B57D0.svg)](#architecture--license-clean-stack)
[![Output](https://img.shields.io/badge/Output-1080p%20CFR%20H.264%2FAAC-166534.svg)](#audio-dsp--encoding)

Hema replaces headless-browser and GPL codec pipelines with a single native binary built on **Blood + C99 FFI**. Whether you are rendering a 60fps SaaS launch film, a narrated infinite-canvas whiteboard explainer with lip-synced characters and live physics simulations, a 16:9 kinetic showreel, a 9:16 editorial short, a captioned B-roll cut, or a Full HD broadcast news package, Hema compiles and renders it directly to standards-compliant H.264/AAC MP4 — with **zero Chromium/Playwright, zero FFmpeg (`libav*`), and zero `libx264`/`libx265`**.

---

## What You Can Build with Hema

Hema combines **five full native engines** inside one portable binary:

| Engine | Primary Commands | What It Does |
| :--- | :--- | :--- |
| **1. Living Whiteboard, 3D & STEM** | `hema doodle` | Infinite Camera Canvas with 2.5D parallax, real studio hands drawing SVG/PNG/JPG traces, diagonal color reveal, native C99 Z-sorted 3D models (`mesh_3d`), Anatomical FK studio characters with phoneme WAV lip-sync, Catmull-Rom splines, 2D elastic physics (`physics_swarm`), RC ODE circuit simulation (`circuit_sim`), and detached multi-puppet flocks. |
| **2. Composable Motion Graphics** | `hema compose`, `hema styles`, `hema modules` | Declarative JSON timelines mixing **51 built-in scene modules** and **32+ visual styles** — Swiss aperture showreels, UI morph loops, risograph zines, oscilloscope synths, archival raster collages (`MULTIPLY`/`SCREEN`/`OVERLAY`/`DARKEN` blend modes & zoetrope rings), optical glows, and 2-pass Gaussian text bloom. |
| **3. Product Launch, Social & B-Roll** | `hema launch`, `hema glass`, `hema showreel`, `hema short`, `hema broll` | Apple-keynote and dark-SaaS launch packs, live frosted Apple Liquid Glass backdrop blur, 128 BPM agency showreels, 9:16 editorial Shorts/Reels/TikTok layouts, and word-synced karaoke B-roll captioning. Also includes `blueprint`, `bauhaus`, and `neon` render modes. |
| **4. Broadcast & Media Suite** | `hema news` / `hema broadcast` | 6 declarative 1080p broadcast presets (`news_hybrid`, `flagship_show`, `discovery_doc`, `academy_lecture_v3`, `ident_promo`, `music_video`), native H.264 moving video B-roll decoding, monotonic slow-drift Ken Burns, 10 native Cairo transitions, 51-territory offline Natural Earth Africa vector map, breaking ticker, companion posters, `2x3` QA contact sheets, and `probe_report.json`. |
| **5. Interop, QA, Workbench & Agents** | `hema import-html`, `hema import-remotion`, `hema doctor`, `hema audit`, `hema workbench`, `hema skill` | Transpile HyperFrames HTML/CSS/GSAP and Remotion TSX into native Hema timelines, export OpenTimelineIO (`.otio`) drafts for DaVinci Resolve / Premiere / CapCut, run automated collision/alignment/safe-zone fixes, enforce the Anti-AI-Slop Critic Gate, preview frames over HTTP with a built-in `/mcp` JSON-RPC endpoint, and bundle 5 AI agent `SKILL.md` guides. |

---

## 1. Living Whiteboard, Native 3D & Character Engine

Built for educational explainers, STEM breakdowns, biology/physics stories, and long-form narrated videos (from 30 seconds to 30+ minutes):

- **Infinite Camera Canvas & 2.5D Parallax:** Place stations anywhere in world space with sweeping hand-drawn connectors, smooth camera pans, grand overview zoom-outs (`cam_zoom: 0.25-0.36`), and per-layer `depth_z` parallax.
- **SVG & Raster Image-to-Doodle (`hema_raster_trace.c`):** Parses native SVG paths (`M/L/C/Q/Z`) and traces PNG/JPEG/WebP rasters via Canny contour extraction with adaptive background alpha keying, studio cutout hands (`marker_hand_right.png`, `eraser_hand_right.png`), and diagonal color reveal.
- **Native C99 Z-Sorted 3D Engine (`mesh_3d`):** Zero-GPU, backface-culled cel/glossy shaded 3D models with crisp ink outlines — built-in `dna_helix`, `molecule`, `planet` (with tilted ring and orbiting moon), and `torus`.
- **Anatomical Forward Kinematics (FK) Studio Characters (`hema_characters.c`):** Vector-rendered at infinite resolution with smooth round-joined limbs, mirrored hands, blinking eyes, automatic walk → arrive → pose transitions, and **6-shape phoneme lip-sync** driven directly by narrator WAV RMS energy.
  - **7 archetypes:** `bearded_man`, `woman_scientist`, `business_woman`, `student_youth`, `engineer_builder`, `stick_beard`, `stickman`
  - **7 actions:** `talk`, `walk`, `point_right`, `point_left`, `wave`, `think`, `celebrate`
- **Built-In STEM Simulations & Living Actors:**
  - `physics_swarm`: deterministic pairwise 2D circle-circle elastic collision chamber with wall bounce and velocity vectors.
  - `circuit_sim`: real-time RC ODE solver ($V_c(t) = 1 - e^{-t/\tau}$ charging/discharging) driving a live oscilloscope card and LED glow.
  - `callout_label` & `state_glow`: timed leader arrows, auto-sized pill badges, and pulsing event indicators.
  - `sprite_puppet` & Catmull-Rom splines (`catmull_loop`, `catmull_once`): detach drawn illustrations into flying multi-puppet flocks with velocity-tangent banking and optional sprite-sheet frame animation.

```bash
./dist/hema doodle --svg examples/neural_brain_rocket.svg out.mp4 --title "HOW IT WORKS"
./dist/hema doodle --image examples/rocket_launch.jpg out.mp4 --title "LAUNCH"
./dist/hema doodle --canvas-json demos/21-v22-studio-characters/canvas.json out.mp4
```

See [skill/hema-doodle/SKILL.md](skill/hema-doodle/SKILL.md) and [docs/SVG_DOODLE_GUIDE.md](docs/SVG_DOODLE_GUIDE.md).

---

## 2. Composable Motion Graphics & Launch Films

Every scene in `pkg/core/src/composer.blood` is driven by declarative `film.json` timelines and native Cairo/Pango graphics primitives:

- **51 Built-In Scene Modules (`hema modules`):** Includes `swiss_aperture`, `variable_wordmark`, `easing_race`, `morph_polygons`, `truchet_tiles`, `morph_3d_cloud`, `motion_blur_flash`, `ui_morph_study`, `physics_bounce`, `generative_grid_morph`, `isometric_pillars_3d`, `kinetic_marquee_rows`, `particle_galaxy_3d`, `dot_wave_halftone`, `ribbon_loop_trail`, `onion_skin_bounce`, `recipe_illustrated`, `archival_collage_reel`, `app_commercial_showcase`, `screen_to_wall_studio`, `brand_launch_commercial`, `saas_ui_launch_remake`, and more.
- **Studio Optical Primitives:** `fill_rect_grad` (Cairo linear gradients), `fill_optical_glow` (5-stop cubic radial glow without banding), `draw_text_glow` (2-pass separable Gaussian text bloom), `draw_liquid_glass_panel` (multi-pass ARGB32 backdrop blur with specular rims), and pure-vector glyph outlines via `pango_cairo_layout_path`.
- **Universal Raster & Cutout Compositing:** Cached PNG/JPEG/WebP/BMP/TIFF loading (`gdk-pixbuf`) with `OVER`, `MULTIPLY`, `SCREEN`, `OVERLAY`, and `DARKEN` blend modes plus radial zoetrope rings.
- **Launch & Social Templates:**
  - `hema launch <apple_keynote|google_kinetic|dark_saas_studio|editorial_minimal> [brief.json] [out.mp4]`
  - `hema glass [config.json] [out.mp4] [--threads N]`
  - `hema showreel [config.json] [out.mp4] [--otio out.otio] [--threads N]`
  - `hema short [config.json] [out.mp4] [--otio out.otio]` (1080×1920 vertical editorial)
  - `hema broll <input.mp4> [config.json] [out.mp4] [--threads N]` (karaoke word-synced captions + glass HUD)
  - `hema blueprint | bauhaus | neon` (stylized kinetic presets)

```bash
./dist/hema styles
./dist/hema modules
./dist/hema compose --init swiss_grid my_film.json
./dist/hema compose my_film.json "" out.mp4
./dist/hema compose demos/01-swiss-aperture-showreel/film.json "" showreel.mp4
./dist/hema launch apple_keynote examples/launch_restockpo.json launch.mp4
```

See [EXTENDING_HEMA.md](EXTENDING_HEMA.md), [docs/TEMPLATES_REFERENCE.md](docs/TEMPLATES_REFERENCE.md), and [skill/hema-launch/SKILL.md](skill/hema-launch/SKILL.md).

---

## 3. Broadcast & Media Suite (v3.3.0)

Drive any broadcast, documentary, lecture, ident, or music-video format from a single `render_job.json`:

```bash
./dist/hema news --job demos/22-hema-news-v3/render_job.json
# Alias:
./dist/hema broadcast --job demos/22-hema-news-v3/render_job.json
```

| Preset | Format & Target | Highlights |
| :--- | :--- | :--- |
| `news_hybrid` | `24fps`, `-14.0 LUFS` | Regional news packages & Breaking News Flashes (`is_breaking: true` adds frosted glass scrolling ticker + automatic lower-third lift). |
| `flagship_show` | `24fps`, `-14.0 LUFS` | Warm Stone (`#F5F4F0`) boards with 51-territory offline Natural Earth Africa vector choropleth map, comparison bars + funnel, 3-column comparative matrix, and animated radial KPI donuts. |
| `discovery_doc` | `30fps`, `-16.0 LUFS` | Mini-documentaries with floating Liquid Glass `discovery_scale_card` overlays (4 hairline vector diagrams: `scale_bar`, `orbit_arc`, `temp_spectrum`, `concentric_rings`). |
| `academy_lecture_v3` | `24fps`, `-14.0 LUFS` | Flat-matte `#F3F2EE` Swiss-Editorial lectures with 5 rotating spreads, top header pills, dynamic presenter footer, live 16-bar FFT audio waveform, and optional `300Hz-3400Hz` vocal-band pause auto-sync. |
| `ident_promo` | `30fps`, `-14.0 LUFS` | Station idents with Obsidian Africa vector map, animated `#D99B26` multi-hub flight arcs, and kinetic glass cards. |
| `music_video` | `24/30fps`, `-14.0 LUFS` | Minimal top-left badge, `0.16s` lyric-synchronized cuts, 5-zone single-line serif lyrics, mirrored FFT equalizer bars, and `3px` progress line. |

- **Native Moving H.264 B-Roll (`hema_video_reader.c`):** Set `"kind": "video"` with `"trim_in"` and `"trim_out"` on any scene. Decodes H.264 `.mp4`/`.mov` files natively via pure-C99 ISO-BMFF + Cisco `libopenh264` with `1920x1080` cover-mode fitting and live 3-pass Gaussian backdrop blur.
- **Monotonic Slow-Drift Ken Burns:** Still photographs glide forward monotonically (`z1 >= z0`, capped `<= 0.065` drift) and never reverse or bounce back.
- **10 Native Cairo Transitions (`transition`, `transition_sec`):** `crossfade`, `dip_to_black`, `dip_to_white`, `slide_left`, `slide_right`, `slide_up`, `wipe_left`, `wipe_diagonal`, `iris_zoom`, and `luma_curtain`.

See [skill/hema-news/SKILL.md](skill/hema-news/SKILL.md).

---

## 4. Audio DSP, Encoding & Bundled Typography

- **48 kHz Pure-Blood Audio Synthesizer (`pkg/core/src/audio_dsp.blood`):** Generates procedural sound beds, bass hits, whooshes, marker foley (velocity-coupled to drawing speed), and LUFS loudness mastering.
- **Pure-C WAV/PCM Loader & Analyzer (`hema_audio_in.c`):** Loads 16-bit PCM & 32-bit IEEE float WAVs with beat, RMS, kick, and FFT energy extraction.
- **Async 4-Slot `pthread` Ring-Buffer Encoder (`hema_encoder.c`):** Overlaps Cairo rendering with BT.709 BGRA→I420 conversion, Cisco `libopenh264` (BSD-2-Clause) video encoding, VisualOn `libvo-aacenc` (Apache-2.0) AAC-LC encoding, and Hema's zero-dependency MIT ISO-BMFF MP4 muxer (`hema_mp4_muxer.h`). Pass `--threads 0` to auto-detect CPU cores or `--threads N` to cap workers.
- **16 Bundled Studio Fonts (`assets/fonts/`):** Auto-registered via Fontconfig with portable aliases (`@display`, `@display-bold`, `@syne`, `@grotesk`, `@grotesk-reg`, `@ui`, `@ui-reg`, `@serif`, `@serif-bold`, `@mono`, `@mono-reg`, `@hand`) so renders match identically across machines.

---

## 5. Quality Gates, Interop, Workbench & AI Agents

- **Hema Doctor & Anti-AI-Slop Critic Gate (`doctor.blood`, `slop_guard.blood`):** Detects bounding-box collisions, alignment drift, safe-zone clipping, and generic copy slop — with auto-fix support:
  ```bash
  hema doctor all
  hema doctor --fix glass my_launch.json
  hema audit showreel
  ```
- **Visual Reference & Bitstream QA Scripts (`scripts/`):**
  - `scripts/distill_reference.py`: extracts a labeled multi-frame storyboard + telemetry from a reference MP4.
  - `scripts/qa_side_by_side.py`: builds a side-by-side comparison sheet and runs an external 0-error bitstream audit.
- **Web Video Importers & NLE Export:**
  ```bash
  hema import-html examples/hyperframes_sample.html out.hema.json --render out.mp4
  hema import-remotion my_comp.tsx out.hema.json --render out.mp4
  hema showreel config.json out.mp4 --otio timeline.otio   # DaVinci Resolve / Premiere / CapCut
  ```
- **Live Workbench & MCP Server (`app/src/main.blood`, `web/workbench/`):**
  ```bash
  hema workbench 8787 ./web/workbench
  ```
  Serves interactive frame previews and exposes a built-in `/mcp` JSON-RPC endpoint (`hema_render_showreel`, `hema_render_short`, `hema_render_doodle`, `hema_render_news`, `hema_audit_slop`, `hema_import_html`).
- **5 Bundled Agent `SKILL.md` Guides (`skill/` & `npm/skills/`):**
  - `hema-video-engine`: Master router
  - `hema-general`: Architecture, licensing, build, and QA governance
  - `hema-doodle`: Infinite canvas, 3D mesh, Anatomical FK characters, physics, circuits
  - `hema-launch`: Launch films, Liquid Glass, kinetic motion graphics, reference remakes
  - `hema-news`: All 6 broadcast presets, transitions, and moving video B-roll

---

## Quickstart

### Option 1: Build Locally on Linux (Debian / Ubuntu)
```bash
git clone https://github.com/GNTI-X/hema.git
cd hema
./scripts/install.sh
./dist/hema doctor all
./dist/hema news --job demos/22-hema-news-v3/render_job.json
```

### Option 2: Docker
```bash
docker compose build
docker compose run --rm hema news --job demos/22-hema-news-v3/render_job.json
```

### Option 3: npm CLI (Zero-Compile on Linux x64 via `@gnti-x/hema`)
```bash
npm install -g @gnti-x/hema
hema init-skills ./skills
hema doctor all
hema compose demos/01-swiss-aperture-showreel/film.json "" out.mp4
```
On Linux x64 (`glibc 2.36+`), `@gnti-x/hema` automatically pulls `@gnti-x/hema-linux-x64` built on **Debian 12 (`bookworm`)**, bundling `assets/` plus permissive codec libs (`libopenh264.so.7`, `libvo-aacenc.so.0` via `$ORIGIN/../lib` rpath) — no Blood compiler needed. Ensure the standard host rendering libraries are installed (`libcairo2`, `libpango-1.0-0`, `libpangocairo-1.0-0`, `libfontconfig1`, `librsvg2-2`, `libgdk-pixbuf-2.0-0`). On older glibc, musl/Alpine, or non-x64 hosts, run `hema setup` for source-build instructions.

### Complete CLI Reference
```bash
hema --version
hema guide [list|agent|templates|doodle|doctor]
hema skill [print|install <dir>]
hema template list | clone <name> <out.json>
hema styles | modules
hema compose [--init <style> <film.json>] | <film.json> [audio] [out.mp4]
hema doodle [doodle.json | --svg <file> | --image <file> | --canvas-json <file>] [out.mp4]
hema launch <apple_keynote|google_kinetic|dark_saas_studio|editorial_minimal> [brief.json] [out.mp4]
hema glass | showreel | short [config.json] [out.mp4] [--otio out.otio] [--threads N]
hema broll <input.mp4> [config.json] [out.mp4] [--threads N]
hema news | broadcast --job <render_job.json>
hema blueprint | bauhaus | neon [args...]
hema doctor [--fix] <all|glass|showreel|short|doodle>
hema audit <showreel|short|doodle|launch>
hema import-html | import-remotion <input> <out.hema.json> [--render out.mp4]
hema workbench [port] [static_dir]
```

---

## Reference Demos (`demos/`)

Hema ships with **23 runnable demo projects** spanning every engine:

- **Motion Graphics, UI & Commercials (`01`–`11`):** Swiss aperture showreel, 8-phase UI morph study, kinetic 3D reel, orbital halftone reel, animator principles, 30s illustrated cocktail recipe, 9:16 archival collage reel, app commercial showcase, screen-to-wall studio, brand launch commercial, and SaaS UI launch remake. See [demos/README.md](demos/README.md).
- **Living Whiteboard, STEM, 3D & Characters (`12`–`21`):** Multi-board doodle explainer, Sun-to-Earth explainer, 7-minute infinite canvas, living doodle Sun-to-Earth, STEM living experiment, extreme living puppets, 2-minute *Drosophila* story, physics/ODE limits showcase, native 3D + characters (`20`), and Anatomical FK studio characters (`21`).
- **Broadcast & Media Suite (`22`–`23`):** Hybrid regional news package (`22`) and all 6 presets + moving H.264 video B-roll + 10 transitions (`23`).

---

## Architecture & License-Clean Stack

| Layer | Location | License | Role |
| :--- | :--- | :--- | :--- |
| **CLI, Workbench & `/mcp`** | `app/src/main.blood` | MIT | Subcommand router, HTTP preview server, JSON-RPC MCP endpoint |
| **Core Engine** | `pkg/core/src/` | MIT | Scene graph, 51-module composer, whiteboard, launch packs, captions, audio DSP, importers, doctor, slop guard |
| **Blood FFI Bridge** | `pkg/media_ffi/src/` | MIT | `NativeMedia` service declarations and typed Blood wrappers |
| **Native C99 Kernels** | `pkg/media_ffi/csrc/` | MIT | Cairo canvas, 3D engine, FK characters, broadcast presets, transitions, Canny tracer, ISO-BMFF muxer & demuxer, OpenH264/AAC encoder |
| **Dynamic Runtime Libs** | System (`apt`) | BSD-2 / Apache-2.0 / MIT / LGPL-2.1 | `libopenh264`, `libvo-aacenc`, `libcairo`, `libpango`, `libharfbuzz`, `libfontconfig`, `libgdk_pixbuf`, `librsvg`, `glib` |

Hema does **not** link or bundle FFmpeg (`libav*`), `libx264`, `libx265`, Chromium, Electron, Playwright, or Puppeteer. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for the full dependency inventory.

## Documentation & Governance
- [Architecture & Extending Hema](EXTENDING_HEMA.md)
- [AI Agent Operator Guide](docs/AGENT_GUIDE.md)
- [Templates Reference](docs/TEMPLATES_REFERENCE.md)
- [SVG & Raster Doodle Guide](docs/SVG_DOODLE_GUIDE.md)
- [Doctor & QA Guide](docs/DOCTOR_AND_QA_GUIDE.md)
- [Contributing Guide](CONTRIBUTING.md)
- [Security Policy](SECURITY.md)
- [Code of Conduct](CODE_OF_CONDUCT.md)
- [Third-Party License Notices](THIRD_PARTY_NOTICES.md)
- [Changelog](CHANGELOG.md)

## License
MIT License. See [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
