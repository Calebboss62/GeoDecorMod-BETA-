# Android64 API audit — Geometry Dash 2.2091

Status: **source-level binding audit complete; Android runtime behavior is not verified.**

This audit checks the current official Geode bindings repository at `bindings/2.2091/GeometryDash.bro` and the matching inline implementation files. It supersedes assumptions carried forward from the earlier 2.2081 audit where the 2.2091 platform declarations differ.

Official sources:
- https://github.com/geode-sdk/bindings/tree/main/bindings/2.2091
- https://github.com/geode-sdk/bindings/blob/main/bindings/2.2091/GeometryDash.bro
- https://github.com/geode-sdk/bindings/blob/main/bindings/2.2091/inline/LevelEditorLayer.cpp
- https://github.com/geode-sdk/bindings/blob/main/bindings/2.2091/inline/EditorUI.cpp
- https://github.com/geode-sdk/bindings/blob/main/bindings/2.2091/Cocos2d.bro

## Critical Android64 finding

The following declarations exist in the 2.2091 binding file, but their address lists do **not** include Android/Android64. A declaration being visible to C++ does not make a callable Android binding available.

| API used or considered | 2.2091 binding platforms | Android64 status |
|---|---|---|
| `GameObject::createWithKey(int)` | Windows, macOS, iOS | **Not bound** |
| `GameObject::objectFromVector(...)` | Windows, macOS, iOS | **Not bound** |
| `LevelEditorLayer::createObject(int, CCPoint)` | Windows, macOS, iOS | **Not bound** |
| `LevelEditorLayer::addObjectFromVector(...)` | Windows, macOS, iOS | **Not bound** |
| `LevelEditorLayer::createObjectsFromString(...)` | Windows, macOS, iOS | **Not bound** |
| `EditorUI::pasteObjects(std::string, bool, bool)` | Windows, macOS, iOS | **Not bound** |

The 2.2091 inline implementations also place several editor helpers behind Windows/iOS compile guards. Those implementations are not an Android fallback.

## Additional Android inventory and entry-point findings

| API | 2.2091 binding platforms | Android64 conclusion |
|---|---|---|
| `LevelEditorLayer::getAllObjects()` | Windows, macOS, Apple Silicon, iOS | No Android address; do not call from the live scanner |
| `MenuLayer::init()` | Windows, macOS, Apple Silicon, iOS | No Android address; no longer used as the entry hook |
| `EditorUI::init(LevelEditorLayer*)` | Windows, macOS, Apple Silicon, iOS | No Android address; no longer used as the entry hook |
| `CCLayer::onEnter()` | macOS, Apple Silicon, iOS | Virtual Cocos2d lifecycle method; no Android address listed, so the current vtable-hook strategy still needs on-device verification |

The live scanner has been removed from the Android UI. Its button now explains that
scanning is deferred. The direct `MenuLayer::init` and `EditorUI::init` hooks were
replaced with one `CCLayer::onEnter` virtual override that identifies those layer
types with `typeinfo_cast`. This is a candidate vtable-based entry strategy, not
a verified Android hook. A green compile does not prove that it is called on-device.

## Consequence for the current implementation PR

The earlier editor prototype called `GameObject::createWithKey` for preview/candidate inspection and `LevelEditorLayer::createObject` to apply objects. Both routes are absent from the Android64 address lists.

Those calls have now been removed from the reachable editor UI path. The current Android editor popup is limited to settings and a plan-information summary. Live object inventory is also disabled because `LevelEditorLayer::getAllObjects()` has no Android64 address. It does not create, preview, apply, or undo level objects.

**Do not reintroduce or enable those routes for Android.** A successful Android64 compile proves compilation/linking of that configuration, not that an absent platform binding can safely execute at runtime.

## Safer next implementation boundary

1. Keep the portable planner, theme analysis, placement validation, and transaction tests.
2. Implement visual preview only with Cocos2d sprite/frame APIs whose Android64 bindings have been checked; do not instantiate `GameObject` through an unbound factory.
3. Keep Apply and Undo out of the Android UI until a genuine Android-bound object creation/insertion route and undo behavior are found.
4. Investigate Android-bound editor serialization/clipboard paths from the official 2.2091 bindings. Do not assume the Windows/iOS paste implementation applies to Android.
5. Add a compile-time API contract for every selected Android call and test on an actual Android 2.2091 + Geode 6.0.0 device.

## Verified compatibility target

- Geometry Dash: **2.2091**
- Geode: **6.0.0**
- Platform: **Android64**

This document records source-level declarations only. It does not claim an on-device preview, object insertion, undo, or redo has been tested.
