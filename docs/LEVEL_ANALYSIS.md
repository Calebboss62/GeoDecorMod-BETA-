# Level analysis data path

1. The asynchronous Geode 5.11.2 file picker selects a reference file. The integration reads .gmd plist text or a legacy compressed .lvl file with Geode file utilities; it never creates a GJGameLevel or writes to the selected path.
2. The independent plist reader extracts k4 from the standard key/string tags or older k/s tags. Legacy raw comma-separated level strings are accepted. GMD2 ZIP archives are rejected because the SDK ZIP extractor cannot enforce a decompressed-size limit before it allocates an entry.
3. The portable codec validates and decodes standard or URL-safe Base64, then streams zlib/gzip data under a 32 MiB output cap. Source files are limited to 48 MiB before read.
4. parseInnerLevelString treats the first semicolon-delimited segment as start-object settings (kA* / kS* fields) and following segments as Geometry Dash object property pairs.
5. analyzeTheme derives color-channel use, palette samples, bounds, density, and coarse visual labels. The result can be saved as a reusable JSON theme template.

## Properties used

- Start object kA6: background texture ID.
- Start object kA7: ground texture ID.
- Start object kS38: initial color-channel definitions; each channel entry contains RGB keys 1/2/3 and channel ID key 6.
- Object keys 1/2/3: object ID, X, Y.
- Object keys 19/21/22: legacy/main/secondary color-channel IDs.
- Object keys 7/8/9: explicit RGB values on color triggers.
- Object key 96: Disable Glow flag.

The parser is read-only, enforces input, segment, and object-count limits, and rejects malformed object records rather than trying to repair them. The optional .gmd export writes only a minimal plist with the analyzed k4 string; it does not restore name, creator, description, or song metadata and is not claimed to be a complete editable level export.
