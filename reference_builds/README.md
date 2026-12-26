# Official reference builds

This directory contains unmodified official OpenVSP binary distributions used
for parity and regression checks while changing the VSPAERO sources.

## Active reference OpenVSP 3.57.1

The [official Windows x64 Python 3.13 archive](https://openvsp.org/download.php)
is preserved byte for byte after extraction. The [manifest](openvsp-3.57.1-manifest.json)
records its URL, SHA-256, tag, commit and all 1,052 files. Older 3.52.2 and
3.51.2 distributions remain historical evidence. See [parity](../parity_tests/README.md)
for reference regeneration and validation.

## Historical OpenVSP-3.51.2-win64

- Version: OpenVSP 3.51.2
- Platform: Windows x64
- Python: 3.13
- Origin: official distribution supplied locally by the repository owner
- Imported: 2026-08-23

Keep this reference build unchanged. New experimental binaries belong in the
normal ignored build directories, not in this folder.

Generated Python `__pycache__` files are excluded from version control; they are
interpreter caches, not reference data. Official executables, extensions, source
files, and bundled test fixtures are retained unchanged.
