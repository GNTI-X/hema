# Security Policy

## Supported Versions

| Version | Supported |
| :--- | :--- |
| `3.3.x` | Yes |
| `3.0.x` - `3.2.x` | Security fixes via upgrade to `3.3.x` |
| `< 3.0.0` | No |

## Scope

Because Hema includes native C99 parsers and decoders, security reports are especially welcome for:
- Out-of-bounds reads/writes or integer overflows in the ISO-BMFF MP4 demuxer (`pkg/media_ffi/csrc/hema_video_reader.c`) or MP4 muxer.
- Malformed JSON inputs in the broadcast job parser (`pkg/media_ffi/csrc/hema_broadcast.c`).
- Malformed WAV/PCM headers in the audio loader.
- Path traversal or unsafe file handling when processing untrusted `render_job.json` manifests.

## Reporting a Vulnerability

Please **do not** open a public GitHub issue for security vulnerabilities.

Instead, report vulnerabilities privately through **GitHub Security Advisories** ("Report a vulnerability" under the repository's Security tab) with:
- A concise description of the issue and affected file(s).
- Minimal reproduction steps or a sample input file.
- Your assessment of potential impact.

We aim to acknowledge reports within 48 hours and provide a fix or mitigation plan within 7 days.
