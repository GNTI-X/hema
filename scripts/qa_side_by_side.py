#!/usr/bin/env python3
"""Generate a labeled side-by-side visual QA comparison sheet between reference and Hema output."""
import os
import subprocess
import sys
from PIL import Image, ImageDraw


def get_duration(path: str) -> float:
    out = subprocess.check_output(
        ["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "default=noprint_wrappers=1:nokey=1", path],
        text=True,
    ).strip()
    return float(out) if out else 10.0


def get_dims(path: str) -> tuple[int, int]:
    out = subprocess.check_output(
        ["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=width,height", "-of", "csv=s=x:p=0", path],
        text=True,
    ).strip()
    parts = out.split("x")
    return int(parts[0]), int(parts[1])


def main() -> None:
    if len(sys.argv) < 4:
        print("Usage: python3 scripts/qa_side_by_side.py <reference.mp4> <hema_output.mp4> <out.png> [t1,t2,...]")
        sys.exit(1)

    ref_p, out_p, save_p = sys.argv[1], sys.argv[2], sys.argv[3]
    # Full bitstream integrity audit (catches any SPS/PPS/AAC decode errors across all frames)
    chk = subprocess.run(["ffmpeg", "-v", "error", "-i", out_p, "-f", "null", "-"], capture_output=True, text=True)
    if chk.returncode != 0 or chk.stderr.strip():
        print("ERROR: Bitstream decode failed on", out_p)
        print(chk.stderr[:1000])
        sys.exit(2)
    print("Bitstream audit PASSED (0 decode errors across all frames):", out_p)
    dur = min(get_duration(ref_p), get_duration(out_p))
    w, h = get_dims(out_p)

    if len(sys.argv) > 4 and sys.argv[4].strip():
        times = [float(x) for x in sys.argv[4].split(",")]
    else:
        times = [round(dur * f, 2) for f in [0.06, 0.18, 0.32, 0.46, 0.60, 0.74, 0.86, 0.95]]

    tw = 360 if h > w else 480
    th = max(140, int(round(tw * h / w)))
    pad = 10

    board = Image.new("RGB", (2 * tw + 3 * pad, len(times) * (th + 22) + (len(times) + 1) * pad), (16, 18, 22))
    draw = ImageDraw.Draw(board)
    tmp_dir = "/tmp/hema_qa"
    os.makedirs(tmp_dir, exist_ok=True)

    for i, t in enumerate(times):
        rf = os.path.join(tmp_dir, f"r_{i}.png")
        of = os.path.join(tmp_dir, f"o_{i}.png")
        subprocess.run(["ffmpeg", "-y", "-ss", f"{t:.3f}", "-i", ref_p, "-frames:v", "1", "-vf", f"scale={tw}:{th}", rf],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=False)
        subprocess.run(["ffmpeg", "-y", "-ss", f"{t:.3f}", "-i", out_p, "-frames:v", "1", "-vf", f"scale={tw}:{th}", of],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=False)
        y = pad + i * (th + 22 + pad)
        if os.path.exists(rf):
            board.paste(Image.open(rf).convert("RGB"), (pad, y + 18))
            draw.text((pad + 4, y + 2), f"REFERENCE | t={t:.2f}s", fill=(220, 225, 235))
        if os.path.exists(of):
            board.paste(Image.open(of).convert("RGB"), (2 * pad + tw, y + 18))
            draw.text((2 * pad + tw + 4, y + 2), f"HEMA RENDER | t={t:.2f}s", fill=(120, 215, 255))

    os.makedirs(os.path.dirname(os.path.abspath(save_p)), exist_ok=True)
    board.save(save_p)
    print(f"Saved side-by-side QA: {save_p}")


if __name__ == "__main__":
    main()
