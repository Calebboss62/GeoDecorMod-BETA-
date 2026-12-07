# PNG asset handling

GeoDecor has a portable PNG metadata gate and a template-to-file bundle validator.

## PNG validation
- Requires the PNG signature and a first 13-byte IHDR chunk.
- Verifies the IHDR CRC-32 and legal color-type/bit-depth combinations.
- Limits dimensions to 4096 per side and 16 megapixels total; file size to 8 MiB.
- Rejects absolute paths, traversal, empty segments, backslashes, and drive prefixes.

## Template asset bundle validation
`AssetBundle` validates in-memory files against a `DecorationTemplate` before import/export:
- At most 256 PNG files and 32 MiB total.
- Every supplied file must have a safe relative PNG path and valid PNG signature/IHDR.
- Duplicate paths are rejected case-insensitively.
- Every non-empty template `imageFile` reference must be present exactly once.
- Missing files and unrelated extra files are rejected.

## Important limitation
This is not a complete PNG decoder: IDAT decompression, all chunk CRCs, and rendered pixels are not checked. The component validates in-memory data only; it does not yet connect the picker to managed save-directory copying or ZIP creation/extraction. PNG files remain reference artwork and do not create Geometry Dash objects.

## Next integration step
Connect the existing asynchronous picker to bounded file reads, run PNG and bundle validation, and copy accepted files into a dedicated mod save subdirectory. Export should serialize the template and package only referenced PNG files, validating archive paths on both import and export.
