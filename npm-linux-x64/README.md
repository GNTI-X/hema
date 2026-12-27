# @gnti-x/hema-linux-x64

Prebuilt Linux x64 (`glibc 2.36+`) native binary (`hema`), bundled permissive codec libraries (`libopenh264.so.7` BSD-2-Clause, `libvo-aacenc.so.0` Apache-2.0 via `$ORIGIN/../lib` rpath), and runtime assets (`fonts/`, `hands/`, `characters/`, `broadcast/africa_110m.json`) for [`@gnti-x/hema`](https://www.npmjs.com/package/@gnti-x/hema).

Built inside **Debian 12 (`bookworm`, glibc 2.36)** so the single prebuilt binary runs on Debian 12+, Ubuntu 24.04+, Ubuntu 26.04+, Fedora, Arch, and other modern glibc Linux distributions.

Install the main CLI package instead:

```bash
npm install -g @gnti-x/hema
```

Host runtime libraries required (stable across distros): `libcairo2`, `libpango-1.0-0`, `libpangocairo-1.0-0`, `libfontconfig1`, `librsvg2-2`, `libgdk-pixbuf-2.0-0` — zero FFmpeg, zero GPL, zero Chromium.

See [github.com/GNTI-X/hema](https://github.com/GNTI-X/hema#readme) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for full documentation and license notices.
