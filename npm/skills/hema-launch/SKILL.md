---
name: hema-launch
description: Studio-grade SaaS UI launch films, Prompt Motion 1:1 remakes, kinetic typography reels, liquid glass, 3D wireframe/collage modules, and studio Cairo gradient + Gaussian optical text bloom rendering in Hema v2.0.0. Use whenever creating product launches, feature reveals, or kinetic brand commercials in Hema.
---
# Hema Launch - Product Launch & Kinetic Motion Graphics

Use this skill for high-impact SaaS product launches, kinetic typography reels, reference remakes, UI morph studies, and editorial brand commercials in Hema.

## Golden Workflow

1. **Distill First:** Extract a multi-frame storyboard of any reference video (`scripts/distill_reference.py`) and inspect every beat before coding.
2. **Rebrand & Zero HUD:** Default `show_hud: false` and rebrand all assets cleanly to the target brand (e.g. `HEMA` / `Hema Studio` / `hema.studio`).
3. **Studio Primitives:**
   - Use `media_ffi.fill_rect_grad` for rounded UI cards and buttons.
   - Use `media_ffi.fill_optical_glow` for smooth atmospheric lighting.
   - Use `media_ffi.draw_text_glow` for 2-pass Gaussian optical text bloom on dark finales.
   - Use `media_ffi.clip_rect(surf, x, y, w, h, radius)` for crisp macro UI framing.
4. **Compose CLI:** `./dist/hema compose <film.json> <audio_or_empty> <out.mp4>`
5. **QA:** Run `scripts/qa_side_by_side.py` (including 0-error bitstream decode audit) and inspect the contact sheet visually before delivery.
