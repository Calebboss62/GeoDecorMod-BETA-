# GMD reference import

GeoDecor's reference-level importer is intentionally independent of the old
GMD-API mod. It reads the selected file through Geode's file utilities and
passes the extracted level string to the portable level parser.

## Supported containers

- `.gmd`: XML plist containing the Geometry Dash `k4` level-string value.
- `.lvl`: compressed level payload.
- `.gmd2`: ZIP container with a `level.data` entry.

These formats are not interchangeable, and this list describes the paths
implemented by `GmdImport.cpp`, not a guarantee that every historical or
third-party variant is accepted.

## Import limits and trust boundary

Before reading a selected file, the importer checks that it is a regular,
non-empty file no larger than 48 MiB. The decoded inner level string is capped
at 32 MiB. A malformed plist, invalid Base64, decompression failure, or
invalid inner level string is rejected with an error.

The current `.gmd2` path extracts `level.data` using Geode's ZIP helper and
checks its extracted size after extraction. That post-extraction check is not
a decompression-allocation limit. Do not treat untrusted `.gmd2` archives as
fully hardened against ZIP bombs until extraction can be performed with a
streaming or preflight uncompressed-size limit.

Reference imports are read-only: the imported document is analyzed and is
never assigned to the active editor level. The old GMD-API mod is not a runtime
dependency.

## Compatibility verification

The project target is Geometry Dash 2.2081 / Geode 5.11.2 / Android64.
The importer uses Geode's file and ZIP helpers, Base64 utility, and the
Cocos2d inflate helper. Android64 compilation and real-device tests must pass
before this importer is described as verified on-device. Portable parser
tests do not exercise Geode's file picker, ZIP extraction, or Android storage
permissions.
