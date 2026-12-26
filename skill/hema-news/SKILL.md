---
name: hema-news
description: End-to-end production and one-shot 1920x1080 rendering guide for Hema v3.3.0 Broadcast & Media Engine (all 6 master-spec presets: news_hybrid with breaking ticker, flagship_show, discovery_doc, academy_lecture_v3 with 16-bar FFT waveform, ident_promo, and music_video with 5-zone lyrics and mirrored FFT equalizer, plus native MIT/BSD MP4/H.264 moving video backgrounds, monotonic slow-drift Ken Burns, vocal-band pause auto-sync, and 10 native Cairo transitions). Use whenever creating, scripting, directing, or rendering any HEMA broadcast news, flagship show, documentary, illustrated lecture, station ident, or music video.
---

# Hema News & Broadcast Engine (v3.3.0)

`hema-news` teaches agents how to produce and one-shot render broadcast-grade `1920x1080` CFR 24fps or 30fps MP4 videos, companion `1920x1080` JPEG posters, `2x3` QA contact sheets, and `probe_report.json` manifests using Hema's 100% MIT/BSD/Apache Blood + C99 native engine (zero Chromium, zero FFmpeg, zero GPL).

## End-to-End Agent Workflow

1. **Research & Script (Editorial Prep):**
   - Verify primary facts, numbers, dates, and source attributions first.
   - Write natural, broadcast-ready narration with zero em dashes, zero en dashes, and zero filler adverbs.
   - Generate or load a 48kHz narration WAV (and optional music bed WAV).
2. **Source Moving Video B-Roll or High-Res Stills:**
   - Prefer real moving H.264 `.mp4`/`.mov` B-roll (`"kind": "video"`, `"trim_in"`, `"trim_out"`) decoded natively via Hema's pure-C99 ISO-BMFF + Cisco OpenH264 BSD decoder with automatic `1920x1080` cover-mode fitting.
   - When using still institutional photographs (`"kind": "photo"`), Hema enforces strict **monotonic forward-only Ken Burns** (`z1 >= z0`, capped `<= 0.065` slow drift). Never reverse or bounce a still image.
3. **Choose One of the 6 Master-Spec Presets:**
   - `news_hybrid`: Regional News Package or Breaking News Flash. Set `is_breaking: true` or `ticker.enabled: true` ONLY on Breaking News Flashes to display the Matte Obsidian Apple Liquid Glass scrolling ticker (lower-thirds lift automatically).
   - `flagship_show`: Chaptered Daily/Weekly TV Show alternating moving B-roll + Apple Liquid Glass overlays with Warm Stone (`#F5F4F0`) boards (`africa_map_legend`, `comparison_bars_funnel`, `comparative_matrix_3col`, `donut_kpis`).
   - `discovery_doc`: `30fps`, `-16.0 LUFS` Mini-Documentary with `discovery_scale_card` overlays (`scale_bar`, `orbit_arc`, `temp_spectrum`, `concentric_rings`).
   - `academy_lecture_v3`: Flat-matte `#F3F2EE` Lecture Stone Swiss-Editorial lecture with top header pills, `PRESENTER:` footer, live 16-bar `#166534` FFT waveform, `6px` progress bar, optional `audio.auto_sync_pauses: true` (300-3400Hz pause snapping), and all 5 rotating spreads (`title_cover`, `editorial_split_50_50`, `pull_quote_synthesis`, `specimen_comparison`, `hairline_ledger`).
   - `ident_promo`: `30fps`, `-14.0 LUFS` Station Idents with `ident_map_dark` (Obsidian Africa vector map + `#D99B26` multi-hub flight arcs) and `kinetic_glass_title`.
   - `music_video`: Minimal top-left `HEMA` badge, `0.16s` lyric-synchronized cuts, 5-zone single-line serif lyrics (`bottom-center`, `lower-left`, `lower-right`, `upper-right`, `center-stage`), mirrored bottom-left/bottom-right FFT equalizer bars, and `3px` progress line.
4. **Pick Native Transitions (`transition` & `transition_sec` per scene):**
   - `crossfade`, `dip_to_black`, `dip_to_white`, `slide_left`, `slide_right`, `slide_up`, `wipe_left`, `wipe_diagonal` (gold accent), `iris_zoom`, `luma_curtain` (HEMA Green parting hairlines).
5. **One-Shot Render & Mandatory QA Gate:**
   ```bash
   ./dist/hema news --job <render_job.json>
   # Alias: ./dist/hema broadcast --job <render_job.json>
   ffmpeg -v error -i <output.mp4> -f null -
   ```
   Always confirm `0` bitstream decode errors and visually inspect the generated `2x3` QA contact sheet before delivering.

## Gotchas

- Never use em dashes or en dashes in broadcast copy.
- Quote bash heredocs (`<< 'EOF'`) when writing JSON with `$` currency figures like `$25K`.
- Keep all overlays inside the `>= 108px` title-safe broadcast margin.
- Omit the breaking ticker on flagship shows, documentaries, and editorial boards unless the segment is a Breaking News Flash (`is_breaking: true`).
