## Summary
Describe what this PR changes and why.

## Checklist
- [ ] Built cleanly with `blood build app.main --release -o dist/hema`
- [ ] Verified zero GPL/FFmpeg/Chromium dependencies introduced
- [ ] Passed `0`-error bitstream decode audit (`ffmpeg -v error -i <mp4> -f null -`)
- [ ] Visually inspected `2x3` QA contact sheet (attach screenshot below for visual changes)
- [ ] Updated `skill/` documentation if JSON schema or CLI flags changed
