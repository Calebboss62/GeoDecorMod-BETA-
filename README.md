# GeoDecor Studio

![GeoDecor Studio thumbnail](assets/geodecor-thumbnail.svg)

**Analyze Geometry Dash levels and build toward amazing custom decorations.**

**Target:** Geometry Dash 2.2081 (Android64)  
**Mod loader / SDK:** Geode 5.11.2

> Development branch only. CI packaging must pass against the selected SDK before its artifact is considered usable. In-game behavior still needs device testing.

## Current foundation

- Read and parse Geometry Dash level data.
- Analyze level colors, palettes, object density, and bounds.
- Estimate visual style and atmosphere; glow is reported cautiously when sprite metadata is unavailable.
- Mix extracted theme data.
- Import .gmd and legacy compressed .lvl files through the independent, bounded read-only parser. GMD2 ZIPs are rejected because Geode 5.11.2 cannot enforce a decompressed-entry limit before allocating the ZIP entry.
- Export a minimal .gmd containing the analyzed k4 level string; full level metadata is not reconstructed.
- Define, validate, parse, and serialize versioned JSON decoration templates.
- Provide a JSON Schema and a sample Neon City theme/template.
- Build portable C++20 tests and an Android64 Geode package through GitHub Actions.

## Android editor safety

The editor popup currently exposes settings and plan information. Live object scanning and object insertion remain disabled until their APIs are verified against the Android64 bindings for the selected Geode 5.11.2 / Geometry Dash 2.2081 target.

The previous 2.2091 API audit is retained as historical research, not as the compatibility contract for this branch. Do not infer Android support from a declaration in a header alone; verify the target-specific binding and then test on a device.

The mod does **not** currently create, preview, apply, or undo editor objects.

## Decoration templates

The template format stores a theme profile, decoration settings, object-ID catalog entries, placement offsets, clearance, glow requirements, and optional relative PNG references.

- [Template format and safety rules](docs/DECORATION_TEMPLATES.md)
- [JSON Schema](docs/decoration-template.schema.json)
- [Neon City example](examples/templates/neon-city.json)

The MATjson adapter handles JSON parsing/serialization. User-facing template file-picker integration may exist in the workspace, but copying PNGs into a managed directory and saving named custom templates still need implementation and verification.

## Next milestones

1. Verify the complete project builds with the Geode 5.11.2 SDK for Android64 and resolve any API migration errors.
2. Expand portable GMD tests with real-world .gmd and .lvl samples, malformed inputs, limits, and round trips.
3. Import/export PNG assets safely alongside templates.
4. Add visual preview using Android-bound Cocos2d rendering APIs.
5. Find and verify an Android-bound editor insertion route before enabling Apply and Undo.

## Build and test

[View GitHub Actions build history](https://github.com/Calebboss62/GeoDecorMod-BETA-/actions)

[View source code](https://github.com/Calebboss62/GeoDecorMod-BETA-)
