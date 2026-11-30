# Read-only level file import formats

GeoDecor's importer extracts a level string for analysis. It does not create a
\`GJGameLevel\`, add anything to the user's saved levels, import custom songs, or
modify the source file.

## Supported containers

| Extension | Container | Extraction |
|---|---|---|
| \`.gmd\` | XML property-list text | Read the plist and locate the \`k4\` level-string value |
| \`.lvl\` | zlib/GZip-compressed plist data | Inflate, then extract \`k4\` |
| \`.gmd2\` | ZIP archive | Read \`level.data\`, then extract \`k4\`; \`level.meta\` and bundled songs are ignored |

The parser handles the common \`<key>/<string>\` plist form and the older
\`<k>/<s>\` form. It then accepts an already-decoded comma-separated level string
or performs URL-safe Base64 decoding and zlib inflation before passing the result
to the portable level-string parser.

## Safety limits

- Maximum input or archive level-data size: 48 MiB.
- Maximum decompressed level data: 32 MiB.
- No GMD2 song file is extracted or written.
- The importer does not call \`DS_Dictionary\` parsing methods or create a live
  Geometry Dash level object; those routes are not assumed to be Android64-bound.
- Malformed containers, missing \`level.data\`, missing \`k4\`, and invalid
  Base64/zlib data return errors rather than changing the level.

## Verification still required

The format parser has been added to the Android64 build, but representative
real-world \`.gmd\`, \`.lvl\`, and \`.gmd2\` fixtures still need automated tests.
A user-facing Android file picker and analysis-result screen are also not wired
into the editor popup yet.
