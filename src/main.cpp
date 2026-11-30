#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/CCLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/cocos/touch_dispatcher/CCTouchDelegateProtocol.h>
#include <Geode/cocos/touch_dispatcher/CCTouchDispatcher.h>
#include "core/LevelString.hpp"
#include "core/DecorationPlanner.hpp"
#include "core/DecorationEngine.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

using namespace geode::prelude;

// ============================================================
// GeoDecor Studio Workspace
// ============================================================

class GeoDecorWorkspace : public geode::Popup {
protected:
    int m_blockSet = 0;
    int m_style = 0;
    int m_intensity = 1;
    bool m_glow = true;

    CCLabelBMFont* m_status = nullptr;

    static constexpr const char* BLOCK_SETS[] = {
        "All Blocks",
        "Solid Blocks",
        "Glow Blocks",
        "Slopes",
        "Details"
    };

    static constexpr const char* STYLES[] = {
        "Modern",
        "Glow",
        "Tech",
        "Simple",
        "Effect Heavy"
    };

    static constexpr const char* INTENSITIES[] = {
        "Light",
        "Medium",
        "Heavy"
    };

    void updateStatus() {
        if (!m_status)
            return;

        auto text = fmt::format(
            "Blocks: {}   |   Glow: {}\nStyle: {}   |   Intensity: {}",
            BLOCK_SETS[m_blockSet],
            m_glow ? "ON" : "OFF",
            STYLES[m_style],
            INTENSITIES[m_intensity]
        );

        m_status->setString(text.c_str());
    }

    CCMenuItemSpriteExtra* makeButton(
        const char* title,
        SEL_MenuHandler callback
    ) {
        auto sprite = ButtonSprite::create(title);
        sprite->setScale(0.72f);

        return CCMenuItemSpriteExtra::create(
            sprite,
            this,
            callback
        );
    }

    bool init() {
        if (!geode::Popup::init(360.f, 390.f))
            return false;

        this->setTitle("GeoDecor Studio");

        auto size = m_mainLayer->getContentSize();

        auto centerX = size.width / 2.f;
        auto centerY = size.height / 2.f;

        // Settings display.
        m_status = CCLabelBMFont::create(
            "",
            "bigFont.fnt"
        );

        m_status->setScale(0.38f);
        m_status->setAlignment(kCCTextAlignmentCenter);

        m_status->setPosition({
            centerX,
            centerY + 125.f
        });

        m_mainLayer->addChild(m_status);

        // Button menu.
        auto menu = CCMenu::create();

        menu->setPosition({
            centerX,
            centerY + 20.f
        });

        m_mainLayer->addChild(menu);

        auto blocks = makeButton(
            "Block Set: Next",
            menu_selector(GeoDecorWorkspace::onNextBlocks)
        );

        blocks->setPosition({0.f, 105.f});
        menu->addChild(blocks);

        auto glow = makeButton(
            "Toggle Glow",
            menu_selector(GeoDecorWorkspace::onToggleGlow)
        );

        glow->setPosition({0.f, 67.f});
        menu->addChild(glow);

        auto style = makeButton(
            "Style: Next",
            menu_selector(GeoDecorWorkspace::onNextStyle)
        );

        style->setPosition({0.f, 29.f});
        menu->addChild(style);

        auto intensity = makeButton(
            "Intensity: Next",
            menu_selector(GeoDecorWorkspace::onNextIntensity)
        );

        intensity->setPosition({0.f, -9.f});
        menu->addChild(intensity);

        auto preview = makeButton(
            "Preview Plan Info",
            menu_selector(GeoDecorWorkspace::onPreview)
        );

        preview->setPosition({0.f, -47.f});
        menu->addChild(preview);

        auto planner = makeButton(
            "Decoration Planner",
            menu_selector(GeoDecorWorkspace::onPlannerStatus)
        );

        planner->setPosition({0.f, -85.f});
        menu->addChild(planner);

        // NEW: Live level scanner.
        auto scan = makeButton(
            "Live Scan: Android API Pending",
            menu_selector(GeoDecorWorkspace::onScanPending)
        );

        scan->setPosition({0.f, -123.f});
        menu->addChild(scan);

        updateStatus();

        return true;
    }

    void onNextBlocks(CCObject*) {
        m_blockSet = (m_blockSet + 1) % 5;
        updateStatus();
    }

    void onToggleGlow(CCObject*) {
        m_glow = !m_glow;
        updateStatus();
    }

    void onNextStyle(CCObject*) {
        m_style = (m_style + 1) % 5;
        updateStatus();
    }

    void onNextIntensity(CCObject*) {
        m_intensity = (m_intensity + 1) % 3;
        updateStatus();
    }

    void onPreview(CCObject*) {
        auto summary = fmt::format(
            "Current decoration setup:\n\n"
            "Block set: {}\n"
            "Glow: {}\n"
            "Style: {}\n"
            "Intensity: {}\n\n"
            "This is a settings and plan summary only. "
            "Android object preview and Apply are disabled until a "
            "verified Android 2.2091 editor insertion API is available. "
            "No level objects are changed.",
            BLOCK_SETS[m_blockSet],
            m_glow ? "On" : "Off",
            STYLES[m_style],
            INTENSITIES[m_intensity]
        );

        geode::createQuickPopup(
            "Decoration Plan Info",
            summary,
            "Back",
            nullptr,
            nullptr
        );
    }

    void onPlannerStatus(CCObject*) {
        auto summary =
            "DECORATION PLANNER\n\n"
            "Planner foundation: READY\n\n"
            "Block DNA matching: IMPLEMENTED\n"
            "Reference matching: IMPLEMENTED\n"
            "Live editor scanning: DEFERRED (Android API audit)\n"
            "Decoration proposals use existing decoration IDs.\n"
            "Android object preview and Apply are disabled pending a verified insertion API.\n"
            "No editor objects are created or changed.";

        geode::createQuickPopup(
            "Decoration Planner",
            summary,
            "Back",
            nullptr,
            nullptr
        );
    }

    // ========================================================
    // LIVE LEVEL SCANNER
    // ========================================================

    void onScanPending(CCObject*) {
        geode::createQuickPopup(
            "Live Scan Deferred",
            "The official Geometry Dash 2.2091 Android64 bindings do not expose "
            "LevelEditorLayer::getAllObjects(). Calling it from the editor UI "
            "would not be safe to assume. Live object inventory is disabled "
            "until an Android-supported object-list route is verified. "
            "Your level is not changed.",
            "Back",
            nullptr,
            nullptr
        );
    }

public:
    static GeoDecorWorkspace* create() {
        auto ret = new GeoDecorWorkspace();

        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// ============================================================
// OPEN WORKSPACE
// ============================================================

static void openGeoDecorStudio() {
    if (auto popup = GeoDecorWorkspace::create()) {
        popup->show();
    }
}

// ============================================================
// ANDROID-FRIENDLIER LAYER ENTRY HOOK
// ============================================================

// MenuLayer and EditorUI do not expose Android64 addresses for their init()
// methods in the 2.2091 bindings. Both inherit CCLayer::onEnter(), so use the
// common virtual lifecycle hook and identify the layer at runtime.
class $modify(GeoDecorStudioLayerLifecycle, CCLayer) {
    void onEnter() override {
        CCLayer::onEnter();

        if (auto menuLayer = typeinfo_cast<MenuLayer*>(this)) {
            if (auto menu = menuLayer->getChildByID("top-right-menu")) {
                if (!menu->getChildByID("geodecor-studio-button")) {
                    auto sprite = ButtonSprite::create("GeoDecor");
                    auto button = CCMenuItemSpriteExtra::create(
                        sprite,
                        this,
                        menu_selector(GeoDecorStudioLayerLifecycle::onGeoDecor)
                    );

                    if (button) {
                        button->setID("geodecor-studio-button");
                        menu->addChild(button);
                        menu->updateLayout();
                    }
                }
            }
        }

        if (auto editorUI = typeinfo_cast<EditorUI*>(this)) {
            if (!editorUI->getChildByID("geodecor-draggable-button")) {
                auto button = GeoDecorDraggableButton::create();
                if (button) {
                    button->setID("geodecor-draggable-button");
                    editorUI->addChild(button, 1000);
                }
            }
        }
    }

    void onGeoDecor(CCObject*) {
        openGeoDecorStudio();
    }
};
