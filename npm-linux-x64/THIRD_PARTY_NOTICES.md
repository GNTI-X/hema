# Third-Party Notices (`@gnti-x/hema-linux-x64`)

This prebuilt Linux x64 package distributes the MIT-licensed `hema` binary together with runtime assets and two permissive, unmodified dynamically linked codec libraries so `hema` runs out of the box without distro SONAME mismatches:

| Library | File | License | Upstream |
| :--- | :--- | :--- | :--- |
| **Cisco OpenH264** | `lib/libopenh264.so.7` | BSD-2-Clause | Debian 12 (`bookworm`) `libopenh264-7` |
| **VisualOn AAC Encoder** | `lib/libvo-aacenc.so.0` | Apache-2.0 | Debian 12 (`bookworm`) `libvo-aacenc0` |

All LGPL-2.1 libraries (`libcairo2`, `libpango-1.0-0`, `libpangocairo-1.0-0`, `librsvg2-2`, `libgdk-pixbuf-2.0-0`, `libglib-2.0-0`) remain dynamically linked against the host system.

Hema does **not** bundle or link FFmpeg (`libav*`), `libx264`, `libx265`, Chromium, Electron, Playwright, or Puppeteer. See [THIRD_PARTY_NOTICES.md](https://github.com/GNTI-X/hema/blob/main/THIRD_PARTY_NOTICES.md) for full details.
