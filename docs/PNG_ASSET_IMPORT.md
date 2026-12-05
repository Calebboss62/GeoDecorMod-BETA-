# PNG asset handling

GeoDecor now has a portable PNG metadata gate for template-referenced artwork.

## Current validation

- Requires the PNG signature and a first 13-byte IHDR chunk.
- Verifies the IHDR CRC-32.
- Checks legal color-type and bit-depth combinations.
- Limits dimensions to 4096 per side and 16 megapixels total.
- Limits candidate files to 8 MiB.
- Reports dimensions, bit depth, color type, and alpha-channel presence.
- Accepts normalized relative PNG references and rejects absolute paths, traversal, empty segments, backslashes, and drive prefixes.

## Important limitation

This is a bounded header validator, not a complete PNG decoder. It does not validate IDAT decompression, every chunk CRC, or rendered pixels. The Geode/game image decoder must still accept the image before it is used in a preview.

The file picker, managed asset-directory copy, overwrite policy, and export bundle are not connected yet. PNG files are reference artwork only; they do not create Geometry Dash objects or grant object IDs.

## Next integration step

Use Geode's asynchronous file picker to select PNGs, validate their bytes with this component, and copy accepted files into a dedicated mod save subdirectory using a sanitized basename. Export should include a template and only its referenced PNG files, with archive path validation on both import and export.
