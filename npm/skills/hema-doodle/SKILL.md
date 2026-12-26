---
name: hema-doodle
description: End-to-end storytelling, scripting, white-background art prompting, voiceover-first timing, Infinite Camera Canvas with 2.5D parallax, native C99 3D models (mesh_3d), pure-vector 2-bone IK studio character rig engine (7 archetypes x 7 actions with 6-shape phoneme WAV lip-sync), Catmull-Rom splines, 2D elastic physics, RC ODE circuit simulation, and multi-puppet flying sprites for narrated whiteboard explainers in Hema v2.2.0. Use whenever creating educational, STEM, biology, electronics, physics, 3D whiteboard, or storytelling videos in Hema.
---
# Hema Doodle - Storytelling & Living Whiteboard Engine (v2.2.0)

Use this skill whenever creating a narrated explainer, educational lesson, STEM breakdown (physics, electronics, biology, microbiology, software architecture), or long-form (1 to 30+ minute) whiteboard video in Hema.

## 1. Visual Storytelling Playbook

1. **Curiosity Hook (Station 0):** Open with a relatable question or clear mental map (`stage_canvas`, `flowchart`, or `image_reveal`).
2. **Sequential World-Space Stations:** Give each mechanism its own spatial neighborhood on the infinite whiteboard (`2,150 px` to `2,600 px` horizontal spacing, `1,350 px` vertical row spacing) connected by sweeping hand-drawn arrows (`has_connector: true`).
3. **Sketch -> Color -> Come Alive (`dynamic: true`):** Let the studio hand trace dark ink contours, wash color across the art, and wake Living Doodle Actors synced to the narration.
4. **Adaptive Alpha Keying:** Hema's C tracer automatically samples corner background color and feathers white, off-white, cream, or lightly shaded paper cleanly to transparent. Still prompt clean bold-ink marker illustrations on solid `#FFFFFF` backgrounds with zero embedded text for the sharpest ink trace.
5. **Grand Overview Zoom-Out (`overview_zoomout`):** Pull the camera out (`cam_zoom: 0.25` to `0.36`) so all stations remain alive together on one infinite canvas.

## 2. Voiceover-First Timing Workflow

1. Generate the full narrator WAV first and measure exact pause timestamps (`rms < 0.012`).
2. Align every station's `start_s`, `draw_end_s`, `reveal_end_s`, `detach_at_s`, and every actor's `trigger_s` / `end_s` directly to those spoken beats.
3. Render with `./dist/hema doodle --canvas-json <canvas.json> <out.mp4>`.

## 3. Optional Extreme Living Whiteboard Arsenal (v2.0.0)

Agents never have to use complex choreography: leaving `path_pts: []`, `path_mode: ""`, `end_s: 0.0`, `depth_z: 1.0`, `frame_fps: 0.0`, and `sprite_frames: []` uses Hema's fast built-in defaults. Escalate selectively when a story calls for it:

- **Timed Callouts (`callout_label`):** Leader arrow + auto-sized pill badge at `(x1, y1)` pointing to `(x0, y0)`, waking at `trigger_s` and optionally fading out at `end_s`.
- **Event-Triggered State Glows (`state_glow`):** Pulsing optical glow, animated rays, and status pill (e.g. `LED: ON!`, `GENE: ACTIVE!`) with `trigger_s` and optional `end_s` toggle.
- **Generalized Catmull-Rom Splines (`path_pts` + `path_mode`):** Pass flat node-local waypoints `[x0, y0, x1, y1, ...]` with `"catmull_loop"` (seamless closed loop) or `"catmull_once"` (open curve) on `linear_stream`, `sprite_puppet`, or `rig_character`.
- **Detached Multi-Puppet Flocks & Sprite Sheets (`detach_at_s` + `sprite_puppet`):** Detach a drawn illustration off the paper at `detach_at_s` so it flies along a spline with velocity-tangent banking, wing flutter, and dashed ink trail. Set `count > 1` for a coordinated flock, and optionally supply `sprite_frames: [...]` + `frame_fps` for multi-frame sprite-sheet animation.
- **Real-Time 2D Elastic Physics Chamber (`physics_swarm`):** Deterministic pairwise circle-circle elastic impulse collision solver with wall bounce and velocity vectors inside `(wx+x0, wy+y0)` of half-size `(rx, ry)`.
- **Real-Time RC ODE Circuit Simulator (`circuit_sim`):** Solves `$V_c(t) = 1 - e^{-t/\tau}$` (charging from `trigger_s`) and exponential discharge (after `end_s`), plotting a live whiteboard oscilloscope card at `(x1, y1)` and driving proportional LED glow at `(x0, y0)`.
- **2.5D Studio Parallax (`depth_z`):** Set `depth_z < 1.0` (e.g. `0.7`) for distant background layers or `depth_z > 1.0` (e.g. `1.15`) for foreground parallax layers during camera pans.
- **Clean Living Stage (`stage_canvas`):** Blank titled whiteboard stage with zero flowchart boxes, ideal for `rig_character`, `mesh_3d`, `physics_swarm`, and custom simulations.

## 4. Native C99 3D Engine & Pure-Vector Studio Character Rig Engine (v2.2.0)

- **Native 3D Actor (`kind: "mesh_3d"`):** Zero-GPU, zero-Chromium, Z-sorted C99 3D renderer with glossy/cel shading and crisp whiteboard ink outlines. Select built-in models via `path_mode`: `"dna_helix"` (rotating 3D double helix), `"molecule"` (3D ball-and-stick organic ring), `"planet"` (shaded planet + tilted ring + orbiting moon), or `"torus"` (backface-culled cel-shaded 3D torus). Control size with `rx` and orbit speed with `speed`.
- **Pure-Vector Studio Character Rig Engine (`kind: "rig_character"`):** Zero static wobbling cutouts. Rendered natively in C99 + Cairo Bezier vector art at infinite resolution with analytic 2-bone IK arms and legs, expressive hands with thumbs and fingers, tailored clothing, sculpted hair and beards, blinking eyes with sclera/iris/catchlights, and **6-shape phoneme lip-sync** driven directly by `audio_wav_rms_at(audio_wav, t_s)`.
  - **Syntax:** Set `path_mode` to `"<preset>"` or `"<preset>:<action>"`.
  - **7 Archetypes:** `"bearded_man"`, `"woman_scientist"`, `"business_woman"`, `"student_youth"`, `"engineer_builder"`, `"stick_beard"`, `"stickman"`.
  - **7 Animated Actions:** `talk` (default), `walk`, `point_right`, `point_left`, `wave`, `think`, `celebrate`.
  - **Automatic Walk -> Arrive -> Pose:** Whenever a character moves from `(x0, y0)` to `(x1, y1)` or follows `path_pts`, Hema automatically runs the full 2-bone IK walk cycle while in motion and transitions smoothly into the target `<action>` upon arrival (e.g. `"bearded_man:point_right"` walks in, arrives, and points at a 3D DNA helix).
