# Hema v0.4.0: Doctor v2 & Visual QA Guide

Every video produced by an AI agent must pass two automated gates plus one visual contact-sheet check before delivery.

## 1. Hema Doctor v2 (Geometric Layout & Font Inspector)

Hema Doctor measures exact ink bounding boxes using the same Pango + Cairo vector engine that renders the final video. It catches layout bugs in milliseconds before you spend time encoding frames.

### Running Hema Doctor
```bash
# Audit all built-in templates at once
hema doctor all

# Audit a single template
hema doctor glass
hema doctor showreel
hema doctor short
hema doctor doodle

# Auto-fix overflowing agent-generated copy in a JSON config
hema doctor --fix glass ./my_launch.json
```

### What Hema Doctor Checks
1. **Unintended Collisions (`collisions`):** Pairwise AABB intersection checks across all elements on every beat. Intentional overlaps (such as text centered inside a frosted glass panel, a highlighter bar behind an impact word, or a mouse cursor clicking a selection box) are explicitly whitelisted (`allow_overlap: true`) and reported separately as `intentional_overlaps`.
2. **Optical Alignment Drift (`align_drifts`):** Verifies that centered headlines, eyebrows, pills, and CTAs sit within `1.0px` of their expected horizontal center (`expected_cx`).
3. **Safe-Zone Clipping (`safe_zone_clips`):** Verifies that no ink box crosses platform safe margins (`48px` horizontal/vertical on 16:9; `48px` horizontal and `120px` top/bottom on 9:16 Shorts/Reels/TikTok).
4. **Studio Font Preset Verification:** Confirms all bundled `@display`, `@syne`, `@grotesk`, `@ui`, `@serif`, `@mono`, and `@hand` presets resolve cleanly via Fontconfig.
5. **Curve Smoothness (`whiteboard_doodle_curves`):** Confirms whiteboard doodles contain smooth multi-point Bezier/spline strokes rather than jagged low-point polylines.

### Interpreting the Output
```text
[hema-doctor] liquid_glass_16x9 | HEALTHY | score=100/100 | checked=13 | collisions=0 | intentional_overlaps=7 | align_drifts=0 | safe_zone_clips=0
```
- **PASS:** `HEALTHY`, `score >= 85`, `collisions=0`, `align_drifts=0`, `safe_zone_clips=0`.
- **FAIL:** Any `ISSUES_FOUND` line prints the exact beat name, offending box IDs, and pixel overlap dimensions (for example `837x17px`). Fix the copy length or run `hema doctor --fix` before rendering.

## 2. Anti-AI-Slop Critic Gate

Run `hema audit <showreel|short|doodle|launch>` (also executed automatically during renders) to verify:
- No cliché AI buzzwords in headlines or hooks.
- Adequate motion diversity and beat pacing.
- Valid audio RMS (not silent, not clipping).

## 3. Mandatory 3x2 Contact-Sheet Visual QA

Even after `hema doctor` reports `100/100 HEALTHY`, agents should always inspect a 6-frame contact sheet of the rendered MP4 to verify visual aesthetics, contrast, blur quality, and typography wrap:

```bash
ffmpeg -y -i ./output.mp4 -vf "fps=0.6,scale=640:-1,tile=3x2" -frames:v 1 ./qa_contact.png
```

Inspect `./qa_contact.png` and verify:
- Every headline and metric number sits cleanly inside its frosted glass card without awkward mid-word wrapping.
- Contrast between foreground text and background aurora/B-roll is immediately readable.
- On doodles, the studio hand tip aligns precisely with the active ink stroke and never clips awkwardly off-frame.
- On B-roll captions, the active word highlight pill tracks cleanly inside the bottom glass bar.
