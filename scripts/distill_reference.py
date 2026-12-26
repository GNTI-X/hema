#!/usr/bin/env python3
"""Distill any reference MP4 into a labeled 16-frame storyboard + ffprobe telemetry."""
import os
import subprocess
import sys
from PIL import Image, ImageDraw


def probe_video(path: str) -> dict:
    cmd = [
        "ffprobe", "-v", "error",
        "-show_entries", "format=duration,size",
        "-show_entries", "stream=codec_type,width,height,r_frame_rate",
        "-of", "default=noprint_wrappers=1", path,
    ]
    out = subprocess.check_output(cmd, text=True)
    info = {"audio": False}
    for line in out.splitlines():
        if "=" not in line:
            continue
        k, v = line.split("=", 1)
        if k == "codec_type" and v == "audio":
            info["audio"] = True
        elif k not in info:
            info[k] = v
    return info


def main() -> None:
    if len(sys.argv) < 3:
        print("Usage: python3 scripts/distill_reference.py <reference.mp4> <out_storyboard.png> [num_frames=16]")
        sys.exit(1)

    ref_path = sys.argv[1]
    out_path = sys.argv[2]
    n_frames = int(sys.argv[3]) if len(sys.argv) > 3 else 16

    info = probe_video(ref_path)
    dur = float(info.get("duration", 10.0))
    w = int(info.get("width", 1920))
    h = int(info.get("height", 1080))
    size_mb = int(info.get("size", 0)) / (1024 * 1024)
    print(f"Reference: {ref_path}")
    print(f"  Resolution : {w}x{h} @ {info.get('r_frame_rate', '?')} fps")
    print(f"  Duration   : {dur:.2f}s | Size: {size_mb:.2f} MB | Audio: {info['audio']}")

    tw = 360 if h > w else 440
    th = max(120, int(round(tw * h / w)))
    cols = 4
    rows = (n_frames + cols - 1) // cols
    pad = 10

    board = Image.new("RGB", (cols * tw + (cols + 1) * pad, rows * (th + 22) + (rows + 1) * pad), (18, 18, 22))
    draw = ImageDraw.Draw(board)

    tmp_dir = "/tmp/hema_distill"
    os.makedirs(tmp_dir, exist_ok=True)
    for i in range(n_frames):
        frac = (i + 0.35) / n_frames
        t = min(dur - 0.05, max(0.05, dur * frac))
        frame_p = os.path.join(tmp_dir, f"f_{i:02d}.png")
        subprocess.run(
            ["ffmpeg", "-y", "-ss", f"{t:.3f}", "-i", ref_path, "-frames:v", "1", "-vf", f"scale={tw}:{th}", frame_p],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=False,
        )
        if os.path.exists(frame_p):
            r, c = divmod(i, cols)
            x = pad + c * (tw + pad)
            y = pad + r * (th + 22 + pad)
            board.paste(Image.open(frame_p).convert("RGB"), (x, y + 18))
            draw.text((x + 4, y + 2), f"#{i + 1:02d} | t={t:.2f}s", fill=(235, 235, 245))

    os.makedirs(os.path.dirname(os.path.abspath(out_path)), exist_ok=True)
    board.save(out_path)
    print(f"Saved storyboard: {out_path}")


if __name__ == "__main__":
    main()
