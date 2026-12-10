# Read-only Geometry Dash level import and GMD export

Reference imports are decoded into a portable analysis document. GeoDecor does
not create a GJGameLevel, add levels to local saves, mutate the selected source,
or insert imported objects into the active editor. ThemeAnalyzer consumes the
document, and Export Template JSON saves the result as a reusable GeoDecor
template.

## Supported formats

- .gmd: XML plist containing the Geometry Dash k4 level-string value.
- .lvl: legacy zlib/gzip-compressed plist, inflated before k4 extraction.
- .gmd2: intentionally unsupported. The old API extracts level.data through a
  ZIP helper that allocates the uncompressed entry before exposing its size.
  Geode 5.11.2's Unzip API provides no preflight entry-size bound, so accepting
  untrusted archives would bypass GeoDecor's decompression memory limit.

The parser accepts standard key/string plist tags, older k/s tags, and the
pre-plist raw comma-separated level string. It decodes URL-safe and standard
Base64, then streams zlib/gzip output under a 32 MiB cap.

## Export behavior and limitation

Export Reference .gmd writes a minimal plist containing the analyzed k4 level
string. It supports GeoDecor's import/export round trip but does not reconstruct
metadata such as level name, creator, description, or song. The app uses an
explicit Save File picker and refuses the exact source path. The result has not
been verified in Geometry Dash as a complete editable level file.

## Safety bounds

- Source input: 48 MiB maximum, checked before reading.
- Decompressed level data: 32 MiB maximum, enforced while inflating.
- Invalid Base64, invalid/truncated compression, malformed plist, missing k4,
  invalid level-string segments, and oversized inputs fail without writing.
- No imported song or archive entry is written to disk.

## Audit of the old HJfod GMD-API

The old source implements:
- ImportGmdFile::getLevelData: direct .gmd reads, compressed .lvl inflation,
  and .gmd2 ZIP extraction.
- handlePlistDataForParsing: NUL cleanup, missing gjver normalization, and
  wrapping pre-plist legacy payloads.
- ImportGmdFile::intoLevel: DS_Dictionary plist parsing, GJGameLevel creation,
  dataLoaded, editor flags, and pre-1.9 k4 fallback.
- ExportGmdFile::getLevelData / intoBytes / intoFile: encodeWithCoder on a live
  GJGameLevel, followed by DS_Dictionary serialization.
- GMD2 song extraction uses metadata validation, MusicDownloadManager paths,
  and file writes.

GeoDecor rewrites the needed read-only k4 extraction, old wrapper handling,
Base64, bounded decompression, and minimal plist encoding. It does not reuse or
port the runtime dependency, list import/export, song installation, or live
GJGameLevel conversion APIs.

## Verification

Portable tests cover valid .gmd, old plist tags, legacy raw strings, compressed
.lvl, malformed and truncated inputs, invalid Base64/compression, 48/32 MiB
limits, and export/import round trips. Android64 CI is the source of truth for
Geode 5.11.2 compatibility.
