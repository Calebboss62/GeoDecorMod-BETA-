// Compile-time contract for the APIs selected for the Android64 editor path.
//
// IMPORTANT: a requires-expression only checks that a declaration exists. It
// does not prove that a non-rebound function has an Android link address.
// The API availability decisions are documented in docs/ANDROID_EDITOR_API_AUDIT.md.

#include <Geode/Geode.hpp>

#include <concepts>

namespace {

// A read-only preview can live under the editor's object layer without adding
// preview nodes to the level's GameObject collection or undo history.
static_assert(requires(LevelEditorLayer* editor) {
    static_cast<cocos2d::CCNode*>(editor->m_objectLayer);
}, "LevelEditorLayer must expose its object layer for a detached preview overlay.");

static_assert(requires(cocos2d::CCDrawNode* draw, cocos2d::CCPoint point,
                       cocos2d::ccColor4F color) {
    draw->drawDot(point, 4.f, color);
}, "CCDrawNode::drawDot must be available for preview markers.");

// Android 2.2081 exposes the GameObject flags and type field used to reject
// gameplay-affecting objects. Read the field directly; do not depend on
// GameObject::getType() having a separately linked Android symbol.
static_assert(requires(GameObject* object) {
    object->m_objectType;
    object->m_isDecoration;
    object->m_isTrigger;
    object->m_isColorTrigger;
    object->m_isSpawnOrderTrigger;
    object->m_isStartPos;
}, "GameObject must expose the fields required for decoration-only filtering.");

// The Android binding marks objectFromVector as Rebinded. This is the supported
// candidate-inspection entry point to investigate; its lifetime and side effects
// still require an Android runtime test before it is used in the catalog.
static_assert(requires(gd::vector<gd::string>& values,
                       gd::vector<void*>& exists,
                       GJBaseGameLayer* layer) {
    { GameObject::objectFromVector(values, exists, layer, false) }
        -> std::same_as<GameObject*>;
}, "GameObject::objectFromVector must expose the Android 2.2081 signature.");

// This method is Android-rebound, but it inserts GameObjects into the editor.
// It is not a preview API and must never be called by Preview/Clear Preview.
static_assert(requires(LevelEditorLayer* editor, gd::string const& data) {
    { editor->createObjectsFromString(data, false, false) }
        -> std::same_as<cocos2d::CCArray*>;
}, "LevelEditorLayer::createObjectsFromString must expose the Android signature.");

// EditorUI::pasteObjects is Android-rebound. Passing noUndo=false is the
// intended native grouped-undo route for the future Apply Decorations action.
// It must remain isolated from the read-only preview path.
static_assert(requires(EditorUI* ui, gd::string data) {
    { ui->pasteObjects(data, false, false) }
        -> std::same_as<cocos2d::CCArray*>;
}, "EditorUI::pasteObjects must expose the Android grouped-paste signature.");

} // namespace
