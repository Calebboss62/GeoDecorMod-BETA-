# Android 64 editor API audit — Geometry Dash 2.2081

Status: **binding declarations checked; Android runtime behavior not yet tested.**

This audit exists to prevent the editor integration from relying on methods that are declared in C++ headers but do not have an Android binding/rebind.

## Sources checked

- This mod's `mod.json` targets Geometry Dash `2.2081` on Android and Geode `5.11.2`.
- Geode's versioned 2.2081 bindings: https://github.com/geode-sdk/bindings/tree/main/bindings/2.2081
- Android64 generated binding headers from a public 2.2081 / Geode 5.0.0 build:
  - [LevelEditorLayer.hpp](https://github.com/mileswolfallen2/FEDL-Geode-mod/blob/main/build/bindings/bindings/Geode/binding_arm/LevelEditorLayer.hpp)
  - [EditorUI.hpp](https://github.com/mileswolfallen2/FEDL-Geode-mod/blob/main/build/bindings/bindings/Geode/binding_arm/EditorUI.hpp)
  - [GameObject.hpp](https://github.com/mileswolfallen2/FEDL-Geode-mod/blob/main/build/bindings/bindings/Geode/binding_arm/GameObject.hpp)
  - [ObjectToolbox.hpp](https://github.com/mileswolfallen2/FEDL-Geode-mod/blob/main/build/bindings/bindings/Geode/binding_arm/ObjectToolbox.hpp)
- The official 2.2081 inline implementation for `LevelEditorLayer` places `addObjectFromVector`, `addToUndoList`, `undoLastAction`, and `redoLastAction` inside a Windows-only compile guard: https://github.com/geode-sdk/bindings/blob/main/bindings/2.2081/inline/LevelEditorLayer.cpp
- The 2.2081 macOS ARM decompilation of `EditorUI::pasteObjects` shows the grouped paste path creating an `UndoObject::createWithArray` record and adding it to the editor undo list: https://gd.tcbot.pro/2.2081/m1/Geometry%20Dash/broma/fn/EditorUI%3A%3ApasteObjects

The generated Android64 headers above were produced with Geode 5.0.0, while this project uses Geode 5.11.2. The next Android64 CI build must confirm that the current SDK still exposes the same signatures.

## APIs suitable for the Android path

| API | Android64 binding note | Intended use |
|---|---|---|
| `LevelEditorLayer::m_objectLayer` | Field present | Parent for a detached preview-only child node |
| `GameObject::m_objectType` and decoration/trigger flags | Fields present | Reject hazards, triggers, start positions, and non-decoration objects after candidate inspection |
| `GameObject::objectFromVector(...)` | Rebinded | Candidate inspection; do not assume its lifetime or side effects until tested in-game |
| `LevelEditorLayer::createObjectsFromString(...)` | Rebinded | Native object creation; this mutates the editor and is not a preview API |
| `EditorUI::pasteObjects(...)` | Rebinded | Future Apply path; with `noUndo=false`, use the native grouped-paste history path |

`EditorUI::pasteObjects` is the preferred candidate for Apply Decorations because its 2.2081 implementation creates a grouped undo record. The decompilation cited above is macOS ARM, not Android, so the Android runtime behavior still needs an in-game test before it is treated as verified.

## APIs not to call directly on Android

The generated Android64 headers declare some methods even when no Android address/rebind is provided. A C++ `requires` expression can see the declaration; it does **not** prove that a call will link on Android.

Do not build the Android path around these methods:

- `ObjectToolbox::sharedState()`, `allKeys()`, or `intKeyToFrame()`: no Android binding/rebind is shown in the generated header. The `m_allKeys` field alone is not useful until a supported Android accessor to an `ObjectToolbox` instance is found.
- `GameObject::createWithKey()`: no Android binding/rebind is shown. Prefer investigating `objectFromVector` instead.
- `GameObject::customSetup()` and `GameObject::getType()`: no Android binding/rebind is shown. Use the available `m_objectType` field and flags on an inspected object.
- `LevelEditorLayer::createObject()`, `addObjectFromVector()`, `addToUndoList()`, `undoLastAction()`, and `redoLastAction()`: do not call these directly from Android code. The inline implementations for several of these are Windows-only in the official 2.2081 bindings.

The compile-time contract intentionally checks only the selected Android-facing declarations and fields. It is not a substitute for the Android64 linker/build result.

## Implementation consequences

### Preview

- Keep preview sprites in a dedicated child node under `m_objectLayer`.
- Do not create or insert preview GameObjects into `m_objects`.
- Do not call `createObjectsFromString` or `pasteObjects` for preview.
- Clear only the dedicated preview node when refreshing or closing the editor.

### Decoration catalog

The Android bindings do not provide a confirmed public `ObjectToolbox` singleton/accessor path. Do not claim that the runtime can enumerate `m_allKeys` yet.

The next catalog step is to use a small, versioned candidate-ID/frame catalog and inspect each candidate with `GameObject::objectFromVector`. The candidate inspector must be validated for:
- the exact 601-slot property-vector shape used by the 2.2081 object parser;
- whether a null or live editor-layer pointer is required;
- whether the returned object is autoreleased or retained;
- whether inspecting an object changes any editor/game-layer collections;
- rejection of every candidate whose type/flags are not strictly decorative.

### Apply and undo

- Prevalidate every generated object before calling the insertion path.
- Use `EditorUI::pasteObjects(serializedObjects, false, false)` only for the explicit Apply action.
- Never manually edit `m_undoObjects` or `m_redoObjects`.
- Do not call `undoLastAction()` or `redoLastAction()` directly from Android code.
- Verify on-device that one Apply creates one undo step and that the normal editor undo/redo buttons affect only the generated group.
- If prevalidation or insertion counts do not match, do not claim success. A safe rollback path must be demonstrated before partial-failure handling is considered complete.

## Current boundary

This audit and `EditorApiContract.cpp` have no runtime behavior. They do not yet render a preview or change a level. The next milestone is a read-only preview overlay backed by a validated, curated decoration catalog.
