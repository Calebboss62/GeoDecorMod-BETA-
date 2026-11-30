# GeoDecor Studio

**Analyze Geometry Dash levels and build toward custom decorations.**

[⬇️ DOWNLOAD ANDROID64 TEST BUILD](https://github.com/Calebboss62/GeoDecorMod-BETA-/actions/runs/46499209397)

**Target:** Geometry Dash 2.2091 (Android64)  
**Mod loader:** Geode 6.0.0

> This is a development test build, not a published Geode release. The Android64 package built successfully in CI, but has not yet been tested in-game.

## Current features

- Read and parse Geometry Dash level data.
- Analyze level colors and palettes.
- Estimate visual style and atmosphere.
- Analyze object density and bounds.
- Mix extracted theme data.
- Import `.gmd`, `.lvl`, and `.gmd2` level files through GMD-API.
- Android64 build through GitHub Actions.

## Safety

The analysis engine reads level data without editing, deleting, or rearranging gameplay objects. Editor placement behavior still needs in-game testing before it can be considered verified.

## Installation for Android testing

1. Open the [Android64 test build workflow](https://github.com/Calebboss62/GeoDecorMod-BETA-/actions/runs/46499209397).
2. In the **Artifacts** section, download **GeoDecorStudio-Android64**.
3. Extract the ZIP archive and locate the `.geode` file.
4. On your Android device, open Geode and install/import the `.geode` file using Geode's mod interface. If needed, place it in Geode's mods folder.
5. Restart Geometry Dash if Geode asks, then try the mod and share any errors or screenshots.

The workflow artifact is temporary and may expire. Check the [build history](https://github.com/Calebboss62/GeoDecorMod-BETA-/actions) for a newer test package if it is unavailable.

## What's coming next

- Custom decoration templates.
- JSON template import/export.
- Theme presets and mixing tools.
- More advanced glow and visual-style analysis.

## Building

The GitHub Actions workflow runs the portable C++20 tests and builds the Android64 Geode package.

[View build history](https://github.com/Calebboss62/GeoDecorMod-BETA-/actions)

[View source code](https://github.com/Calebboss62/GeoDecorMod-BETA-)
