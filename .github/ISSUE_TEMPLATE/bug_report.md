---
name: Bug report
about: Report a rendering, decoding, audio, or CLI bug in Hema
title: "[Bug] "
labels: bug
---

## Description
A clear description of the bug.

## Reproduction
- Command run (e.g., `./dist/hema news --job render_job.json`)
- Preset used (`news_hybrid`, `flagship_show`, `discovery_doc`, `academy_lecture_v3`, `ident_promo`, `music_video`, or whiteboard)
- Minimal `render_job.json` snippet if applicable

## Bitstream & Visual QA
- Output of `ffmpeg -v error -i <output.mp4> -f null -`:
- Attached `2x3` QA contact sheet screenshot (if visual):

## Environment
- OS & architecture:
- Blood compiler version:
