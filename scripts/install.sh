#!/usr/bin/env bash
set -euo pipefail

# Hema v3.3.0 Portable Build & Install Script (Debian/Ubuntu Linux)
# Installs MIT/BSD/Apache native system libraries, builds dist/hema with Blood,
# and optionally symlinks /usr/local/bin/hema + agent SKILL.md files.

echo "[hema-install] Installing native MIT/BSD/Apache rendering & codec libraries..."
if command -v apt-get >/dev/null 2>&1; then
  sudo apt-get update -qq
  sudo apt-get install -y -qq \
    build-essential clang pkg-config \
    libcairo2-dev libpango1.0-dev libfontconfig1-dev \
    librsvg2-dev libgdk-pixbuf-2.0-dev \
    libopenh264-dev libvo-aacenc-dev
fi

if ! command -v blood >/dev/null 2>&1; then
  echo "[hema-install] Blood compiler not found on PATH."
  echo "Install Blood first (or set BLOOD_BIN=/path/to/blood) and re-run."
  exit 1
fi

BLOOD_BIN="${BLOOD_BIN:-$(command -v blood)}"
mkdir -p dist
echo "[hema-install] Compiling Hema v3.3.0 release binary..."
"$BLOOD_BIN" build app.main --release -o dist/hema

echo "[hema-install] Build complete: ./dist/hema"
echo "[hema-install] Agent skills bundled in: ./skill/ (hema-video-engine, hema-general, hema-news, hema-doodle, hema-launch)"
echo "[hema-install] Test with: ./dist/hema news --job demos/22-hema-news-v3/render_job.json"
