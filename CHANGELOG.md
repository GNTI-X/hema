# Changelog

All notable changes to **Hema** are documented in this file.

## [3.4.2] - 2026-12-27
### Fixed
- **Debian 12 (`glibc 2.36+`) Prebuilt Binary Baseline:** Switched the `@gnti-x/hema-linux-x64` release build from `ubuntu-26.04` (glibc 2.43 / `libopenh264.so.8`) to a `debian:bookworm` container (glibc 2.36) so the single prebuilt binary runs on Debian 12+, Ubuntu 24.04+, Ubuntu 26.04+, Fedora, and Arch.
- **Bundled Permissive Codec Libraries (`$ORIGIN/../lib` rpath):** Bundled unmodified `libopenh264.so.7` (BSD-2-Clause) and `libvo-aacenc.so.0` (Apache-2.0) into `@gnti-x/hema-linux-x64/lib/` (keeping all LGPL libs dynamically linked) to eliminate `libopenh264.so.6/.7/.8` SONAME mismatches across distros.
- **Cross-Distro CI Smoke Tests:** Added automated `debian:bookworm`, `ubuntu:24.04`, and `ubuntu-latest` smoke tests (without `libopenh264`/`libvo-aacenc` apt packages installed) plus a strict `GLIBC <= 2.36` ELF version audit.
### Added
- **`hema setup` Fallback:** Added a helpful fallback command and clearer `ld.so` error diagnostics in `npm/bin/hema.js` for unsupported platforms, musl/Alpine, or missing host libraries.

## [3.4.1] - 2026-12-26
### Fixed
- **Zero-Compile OIDC Validation:** First end-to-end GitHub Actions OIDC publish of both `@gnti-x/hema-linux-x64@3.4.1` and `@gnti-x/hema@3.4.1` with Sigstore provenance.

## [3.4.0] - 2026-12-26
### Added
- **Zero-Compile npm Installs (`@gnti-x/hema-linux-x64`):** Added prebuilt Linux x64 `optionalDependency` package bundling the release `hema` binary and runtime `assets/` (16 studio fonts, hands, characters, and offline Africa vector map).
- **`HEMA_ASSETS_DIR` Support (`hema_canvas.c`, `hema_broadcast.c`):** Resolves bundled fonts and the Natural Earth Africa vector map from `HEMA_ASSETS_DIR` when running `hema` from any working directory.
- **Release Binary CI Job (`.github/workflows/npm-publish.yml`):** Installs pinned `blood` v0.0.23 (SHA-256 verified), builds `dist/hema`, audits `readelf -d` for zero FFmpeg/GPL/Chromium links, uploads `hema-linux-x64.tar.gz` to the GitHub Release, and publishes both `@gnti-x/hema-linux-x64` and `@gnti-x/hema` with OIDC provenance.
### Fixed
- Cleaned up remaining pre-v2 `libav*` notes in `docs/TEMPLATES_REFERENCE.md` and `examples/launch_v3_editorial_short.json`.

## [3.3.1] - 2026-12-26
### Fixed
- **Documentation Codec Hygiene:** Updated remaining pre-v2 `libavcodec`/`libavformat`/`libswscale`/`libx264` references in `EXTENDING_HEMA.md` and `docs/AGENT_GUIDE.md` to match the zero-FFmpeg `libopenh264` + `libvo-aacenc` + pure-C ISO-BMFF stack.
- **npm Packaging:** Normalized `bin.hema` to `bin/hema.js` for warning-free publishing and validated GitHub Actions OIDC Trusted Publishing (`--provenance`).

## [3.3.0] - 2026-12-26
### Added
- **10-Transition Broadcast Library (`hema_broadcast_presets.c`):** Offscreen double-buffered Cairo transitions selectable per scene (`crossfade`, `dip_to_black`, `dip_to_white`, `slide_left`, `slide_right`, `slide_up`, `wipe_left`, `wipe_diagonal`, `iris_zoom`, `luma_curtain`).
- **Open-Source Packaging:** Added `npm/` CLI wrapper (`@gnti-x/hema` with `hema init-skills`), `scripts/install.sh`, `CONTRIBUTING.md`, `SECURITY.md`, `CODE_OF_CONDUCT.md`, GitHub Actions CI, and issue/PR templates.
### Changed
- **Monotonic Slow-Drift Ken Burns:** Enforced forward-only zoom (`z1 >= z0`, capped `<= 0.065` drift) so still photographs never reverse or bounce back.
- **Portable Asset Paths:** Replaced all local sandbox paths in `recipes.blood` and demo JSONs with clean relative paths.

## [3.2.0] - 2026-12-26
### Added
- **Native MIT/BSD MP4/H.264 Moving Video Background Reader (`hema_video_reader.c`):** Pure-C99 ISO-BMFF demuxer + Cisco `libopenh264` BSD decoder + BT.709 YUV420p-to-Cairo converter supporting `trim_in`/`trim_out`, keyframe-aware seeking, looping, and `1920x1080` cover-mode fitting under live Apple Liquid Glass blur.

## [3.1.0] - 2026-12-26
### Added
- **Complete 6-Preset Broadcast Suite:** Added `news_hybrid` Apple Liquid Glass breaking ticker with automatic lower-third lift, `comparative_matrix_3col` and `donut_kpis` editorial boards, `discovery_doc` 4-diagram scale cards, `academy_lecture_v3` (all 5 flat-matte spreads + live 16-bar FFT waveform + 300Hz-3400Hz vocal-band pause auto-sync), `ident_promo` Obsidian Africa flight arcs, and `music_video` (5-zone real-time lyrics + mirrored FFT equalizer bars).

## [3.0.0] - 2026-12-26
### Added
- **HEMA Broadcast & News Engine (`hema_broadcast.c`):** One-shot `./dist/hema news --job <render_job.json>` pipeline with true 3-pass Gaussian backdrop-blur Apple Liquid Glass, pure-vector Pango glyph outlines, offline 51-territory Natural Earth Africa vector map, Warm Stone data boards, `-14/-16 LUFS` mastering, companion 1080p poster, `2x3` QA contact sheet, and `probe_report.json`.

## [2.2.0] - 2026-12-26
### Fixed
- Replaced unconstrained 2-bone IK in `hema_characters.c` with **Anatomical Forward Kinematics (FK)**, smooth round-joined limbs, and anatomically mirrored hands.
