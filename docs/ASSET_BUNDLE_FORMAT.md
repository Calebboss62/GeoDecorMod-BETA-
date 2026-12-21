# GeoDecor asset bundle format (draft v1)

This document defines the portable archive contract for a decoration template and its PNG dependencies. It is a format specification, not a claim that archive import/export is implemented.

## Archive layout

A bundle is a ZIP archive with this layout:

```text
manifest.json
template.json
assets/
  <relative PNG paths referenced by template.json>
```

The archive must contain exactly one root `manifest.json` and one root `template.json`. Asset paths are relative to the archive root.

## Manifest

```json
{
  "format": "geodecor-bundle",
  "version": 1,
  "template": "template.json",
  "assets": [
    {
      "path": "assets/glow/edge.png",
      "sha256": "<64 lowercase hexadecimal characters>",
      "size": 1824
    }
  ]
}
```

The `assets` array contains each referenced path exactly once, sorted by bytewise path order. Multiple template decorations may reference the same path. The manifest records each physical file once.

## Required validation

An importer must reject a bundle before writing any extracted file if any of these conditions apply:

- The archive exceeds the configured compressed-size or entry-count limit.
- An entry has an absolute path, drive prefix, empty component, `.`, `..`, backslash, NUL, or non-normalized separator.
- An entry path is duplicated, or two paths collide under ASCII case-folding (important for Android filesystems).
- A symbolic-link or non-regular ZIP entry is present.
- The manifest is malformed, has an unsupported version, or contains duplicate asset paths.
- A listed asset is missing, an unlisted file is present under `assets/`, or a template reference is not listed.
- A PNG exceeds the per-file limit, fails the existing PNG structural/checksum validator, or does not match its manifest size and SHA-256.
- The total uncompressed size exceeds the configured bundle limit.

The importer must validate central-directory metadata and all declared sizes before allocating or writing file contents. If the ZIP library cannot guarantee a pre-allocation uncompressed-size bound, ZIP import must remain disabled rather than relying on a post-allocation check.

## Export rules

The exporter derives dependencies from the validated template using the asset catalog's unique-reference collection. It writes each referenced PNG once, preserves exact path case, computes size and SHA-256 from the bytes actually written, and emits deterministic manifest ordering. Unreferenced library images are not included.

Export must write to a temporary file in the destination directory, close and verify the archive, then atomically rename it to the requested destination. A failed export must not replace an existing destination.

## Android storage rules

The selected destination is supplied by the platform file picker. The application must not assume desktop paths or hard-code shared-storage locations. Imported files are staged in the mod's private data directory and promoted only after the entire archive has passed validation. No archive entry may choose its own destination outside that directory.

## Implementation sequence

1. Implement a portable manifest parser/validator and tests independent of ZIP I/O.
2. Confirm the chosen ZIP library can enforce entry-count and uncompressed-size limits before allocation on Android64.
3. Implement archive read/write behind a narrow adapter and add traversal, collision, truncation, bomb-limit, digest, and round-trip tests.
4. Connect the adapter to Geode's Android file picker only after the portable tests pass.

Until those steps are complete, the existing JSON template and PNG workflows remain separate; do not describe them as a portable bundle archive.
