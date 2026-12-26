# Demo 12: Multi-Board Hybrid Whiteboard Doodle Explainer (`hema doodle --explainer`)

Combines all Hema whiteboard doodle modes into one synchronized 3-board 1080p60 explainer video with native spoken voiceover narration mixed with 48 kHz velocity-coupled marker foley and diagonal color-wash whooshes.

- **Board 1 (`0.00s - 11.80s`):** Classic colored hand-drawn whiteboard architecture (`SCENE JSON` -> `BLOOD + CAIRO` -> `NATIVE MP4`) + dry-erase eraser hand wipe.
- **Board 2 (`11.80s - 24.30s`):** Raster image-to-doodle tracing (`studio_art.jpg`, 105 contours) followed by a diagonal brush sweep revealing full color.
- **Board 3 (`24.30s - 38.20s`):** Hybrid finale combining a traced + color-revealed badge illustration (`engine_badge.jpg`) on the left with a multi-color hand-drawn checklist and `HEMA.STUDIO` sign-off on the right.

## Render Command
```bash
./dist/hema doodle --explainer \
  --art1 demos/12-doodle-explainer/assets/studio_art.jpg \
  --art2 demos/12-doodle-explainer/assets/engine_badge.jpg \
  --audio demos/12-doodle-explainer/assets/voiceover.wav \
  hema_doodle_explainer.mp4
```
