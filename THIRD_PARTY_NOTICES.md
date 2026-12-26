# Third-Party Notices & License Inventory

Hema is distributed under the **MIT License** and is engineered to remain **100% free of GPL/AGPL dependencies, FFmpeg, and Chromium/browser runtimes**. All runtime dependencies are dynamically linked permissive or weak-copyleft libraries compatible with commercial and open-source distribution.

## Dynamically Linked Runtime Dependencies

| Component | Library | License | Role in Hema |
| :--- | :--- | :--- | :--- |
| **Cisco OpenH264** | `libopenh264` | BSD-2-Clause | Real-time H.264 video encoding (`CONSTANT_ID` AVC1 stream) |
| **VisualOn AAC Encoder** | `libvo-aacenc` | Apache-2.0 | 48 kHz stereo raw AAC-LC audio encoding |
| **Cairo** | `libcairo` | LGPL-2.1 / MPL-1.1 | 2D vector, path, gradient, blend-mode, and ARGB32 surface rendering |
| **Pango & PangoCairo** | `libpango-1.0`, `libpangocairo-1.0` | LGPL-2.1 | Internationalized typography layout and glyph rendering |
| **HarfBuzz** | `libharfbuzz` | MIT | OpenType text shaping |
| **Fontconfig** | `libfontconfig` | MIT | System font discovery and matching |
| **GDK-Pixbuf** | `libgdk_pixbuf-2.0` | LGPL-2.1 | Universal PNG/JPEG/WebP/BMP/TIFF raster image decoding |
| **librsvg** | `librsvg-2` | LGPL-2.1 | Native SVG vector rendering |
| **GLib / GObject / GIO** | `libglib-2.0`, `libgobject-2.0`, `libgio-2.0` | LGPL-2.1 | Core object/IO runtime required by Pango, GDK-Pixbuf, and librsvg |

## First-Party MIT Components Inside Hema
- `pkg/media_ffi/csrc/hema_mp4_muxer.h`: Custom zero-dependency ISO-BMFF MP4 muxer (`ftyp`, `mdat`, `moov`, `avc1`/`avcC`, `mp4a`/`esds`, `co64`).
- `pkg/media_ffi/csrc/hema_encoder.c`: Pure-C BT.709 BGRA-to-I420 converter and pthread ring-buffer encode worker.
- `pkg/media_ffi/csrc/hema_audio_in.c`: Pure-C WAV/PCM (16-bit PCM & 32-bit IEEE float) loader and beat/RMS/kick DSP analyzer.
- `pkg/core/src/audio_dsp.blood`: Pure-Blood 48 kHz stereo audio synthesizer and LUFS normalizer.

## Explicitly Excluded Software
Hema does **not** link or bundle FFmpeg (`libavcodec`, `libavformat`, `libswscale`, `libswresample`, `libavutil`), `libx264`, `libx265`, Chromium, Electron, Playwright, or Puppeteer.
