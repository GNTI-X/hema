# Hema Reference Demos

Every folder inside `demos/` contains a verified 1:1 replication of a real-world motion-graphics reference video rendered natively with **Hema** (Blood + Cairo + Pango + `gdk-pixbuf` + FFmpeg, zero Chromium), alongside the exact `film.json` that created it, a side-by-side frame proof (`side_by_side.png`), and an agent-readable `README.md` documenting how it was built and what engine primitives were added.

| Demo | Reference | Resolution / FPS | Duration | Render Time | Speed | Size | Modules Showcased |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| [01-swiss-aperture-showreel](01-swiss-aperture-showreel/) | `@stephanlivera` | `1920x1080 @ 60fps` | `15.0s` (`900f`) | `16.74s` | `53.8 fps` | `5.4 MB` | `swiss_aperture`, `variable_wordmark`, `easing_race`, `morph_polygons`, `truchet_tiles`, `morph_3d_cloud`, `motion_blur_flash`, `aperture_outro` |
| [02-ui-morph-study](02-ui-morph-study/) | `@twoclipping` | `1440x1440 @ 60fps` | `14.0s` (`840f`) | `51.16s` | `16.4 fps` | `882 KB` | `ui_morph_study` (8-phase continuous UI morph loop) |
| [03-kinetic-3d-reel](03-kinetic-3d-reel/) | `@shneural` | `1920x1080 @ 60fps` | `15.5s` (`930f`) | `13.45s` | `69.2 fps` | `5.4 MB` | `physics_bounce`, `figma_glitch_trio`, `generative_grid_morph`, `isometric_pillars_3d`, `kinetic_marquee_rows`, `particle_galaxy_3d`, `claude_dot_outro` |
| [04-ajith-kinetic-reel](04-ajith-kinetic-reel/) | `@ajith_io` | `1920x1080 @ 60fps` | `15.0s` (`900f`) | `17.13s` | `52.5 fps` | `3.5 MB` | `orbital_dots_iris`, `morph_polygons`, `dot_wave_halftone`, `morph_3d_cloud`, `ribbon_loop_trail`, `concentric_ring_type`, `serif_dot_outro` |
| [05-animator-principles](05-animator-principles/) | `@himanshutwtxs` | `1920x1080 @ 60fps` | `15.0s` (`900f`) | `24.43s` | `36.8 fps` | `1.1 MB` | `onion_skin_bounce`, `stretch_snap_grid`, `easing_curve_explainer`, `follow_through_whip`, `radial_progress_dial` |
| [06-illustrated-recipe](06-illustrated-recipe/) | `@Ror_Fly` | `1080x1080 @ 60fps` | `30.0s` (`1800f`) | `39.07s` | `46.1 fps` | `1.98 MB` | `recipe_illustrated` (30s 6-step editorial vector cocktail recipe) |
| [07-archival-collage-reel](07-archival-collage-reel/) | `@LexnLin` | `1080x1920 @ 60fps` | `14.5s` (`870f`) | `37.56s` | `23.2 fps` | `4.53 MB` | `archival_collage_reel` (v1.0.5 native raster image + MULTIPLY + zoetrope ring compositing) |
| [08-app-commercial-reel](08-app-commercial-reel/) | `@gabrielbuzziv` | `1920x1080 @ 60fps` | `15.0s` (`900f`) | `31.39s` | `28.7 fps` | `3.25 MB` | `app_commercial_showcase` (rounded product photography + AI scan + 3D nursery diorama crossfade + iPhone UI) |
| [09-screen-to-wall-studio](09-screen-to-wall-studio/) | `@twoclipping` | `1440x1440 @ 60fps` | `29.0s` (`1740f`) | `58.87s` | `29.6 fps` | `11.10 MB` | `screen_to_wall_studio` (50th module: morph UI + 3x3 photo grid + Golden Hour relight + iOS Lock Screen + Safari print shop) |

## Agent Workflow
See [`EXTENDING_HEMA.md`](../EXTENDING_HEMA.md) for the exact 4-step self-extending workflow any coding agent can follow to dissect a new reference video, add missing Cairo/Blood primitives, rebuild `./dist/hema` in ~10 seconds, and verify frame-by-frame output.
| 10 | `10-brand-launch-commercial` | Ref 15 (`@thismacapital`) | `brand_launch_commercial` | `1920x1080 @ 60fps` | `15.0s` | `33.62s` | `3.7 MB` (vs `5.1 MB`) |
| 11 | `11-saas-ui-launch-remake` | Ref 14 (`@notdwd`) | `saas_ui_launch_remake` | `1920x1080 @ 60fps` | `12.0s` | `24.76s` | `3.4 MB` (Zero-FFmpeg v1.1.0) |
