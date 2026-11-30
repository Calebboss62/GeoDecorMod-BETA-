# GeoDecor Studio

![GeoDecor Studio thumbnail](assets/geodecor-thumbnail.svg)

**Analyze Geometry Dash levels and build toward amazing custom decorations.**

**Target:** Geometry Dash 2.2091 (Android64)  
**Mod loader:** Geode 6.0.0

> Development branch only. The Android64 package build is a CI artifact, not a published Geode release. In-game behavior still needs device testing.

## Current foundation

- Read and parse Geometry Dash level data.
- Analyze level colors, palettes, object density, and bounds.
- Estimate visual style and atmosphere; glow is reported cautiously when sprite metadata is unavailable.
- Mix extracted theme data.
- Inventory live editor object IDs without changing the level.
- Import `.gmd`, `.lvl`, and `.gmd2` level data through the in-project read-only parser; real-world file fixture testing is still required.
- See [supported level-file formats and parser limits](docs/GMD_IMPORT_FORMATS.md).
- Define, validate, parse, and serialize versioned JSON decoration templates.
- Provide a JSON Schema and a sample Neon City theme/template.
- Build portable C++20 tests and an Android64 Geode package through GitHub Actions.

## Android editor safety

The editor popup currently exposes settings and a plan-information summary. Live object scanning is disabled because `LevelEditorLayer::getAllObjects()` has no Android64 binding in the official 2.2091 source. The editor/menu entry now uses a shared `CCLayer::onEnter` virtual hook and still requires on-device verification. The mod does **not** create, preview, apply, or undo editor objects.

The experimental `GameObject::createWithKey` and `LevelEditorLayer::createObject` routes were found to lack Android64 bindings in the official 2.2091 source. They have been removed from the reachable editor UI path. Actual live scanning, object preview, Apply, and Undo remain blocked until Android-supported editor APIs are verified.

See [the Android 2.2091 API audit](docs/ANDROID_2091_EDITOR_API_AUDIT.md).

## Decoration templates

The template format stores a theme profile, decoration settings, object-ID catalog entries, placement offsets, clearance, glow requirements, and optional relative PNG references.

- [Template format and safety rules](docs/DECORATION_TEMPLATES.md)
- [JSON Schema](docs/decoration-template.schema.json)
- [Neon City example](examples/templates/neon-city.json)

The MATjson adapter handles JSON parsing/serialization. User-facing file-picker import/export, copying PNGs into a managed directory, and saved custom templates are not connected yet.

## Next milestones

1. Connect JSON templates to Geode's Android-compatible file picker and per-mod save directory.
2. Import/export PNG assets safely alongside templates.
3. Add actual visual preview using only Android-bound Cocos2d sprite/frame APIs.
4. Find and verify an Android-bound editor insertion route before enabling Apply and Undo.

## Build and test

[View GitHub Actions build history](https://github.com/Calebboss62/GeoDecorMod-BETA-/actions)

[View source code](https://github.com/Calebboss62/GeoDecorMod-BETA-)
