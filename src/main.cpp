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
// DRAGGABLE EDITOR BUTTON
// ============================================================

class GeoDecorDraggableButton :
    public CCNode,
    public CCTargetedTouchDelegate {

protected:
    ButtonSprite* m_button = nullptr;


    CCPoint m_touchStart = CCPointZero;
    CCPoint m_startPosition = CCPointZero;

    bool m_dragging = false;
    bool m_moved = false;

    float m_dragThreshold = 12.f;

    void clampToScreen() {
        auto size = CCDirector::sharedDirector()->getWinSize();

        float halfWidth =
            m_button->getContentSize().width *
            m_button->getScaleX() * 0.5f;

        float halfHeight =
            m_button->getContentSize().height *
            m_button->getScaleY() * 0.5f;

        auto pos = this->getPosition();

        pos.x = std::max(
            halfWidth,
            std::min(size.width - halfWidth, pos.x)
        );

        pos.y = std::max(
            halfHeight,
            std::min(size.height - halfHeight, pos.y)
        );

        this->setPosition(pos);
    }

public:
    static GeoDecorDraggableButton* create() {
        auto ret = new GeoDecorDraggableButton();

        if (ret && ret->init(editorLayer)) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init() {
        if (!CCNode::init())
            return false;

        m_button = ButtonSprite::create("GeoDecor");

        if (!m_button)
            return false;

        m_button->setScale(0.58f);

        this->addChild(m_button);

        auto mod = Mod::get();

        auto winSize =
            CCDirector::sharedDirector()->getWinSize();

        float savedX =
            mod->getSavedValue<float>(
                "editor-button-x",
                -1.f
            );

        float savedY =
            mod->getSavedValue<float>(
                "editor-button-y",
                -1.f
            );

        if (savedX < 0.f || savedY < 0.f) {
            savedX = winSize.width * 0.23f;
            savedY = winSize.height * 0.80f;
        }

        this->setPosition({savedX, savedY});

        clampToScreen();

        return true;
    }

    void onEnter() {
        CCNode::onEnter();

        CCDirector::sharedDirector()
            ->getTouchDispatcher()
            ->addTargetedDelegate(this, -128, true);
    }

    void onExit() {
        CCDirector::sharedDirector()
            ->getTouchDispatcher()
            ->removeDelegate(this);

        auto pos = this->getPosition();

        Mod::get()->setSavedValue<float>(
            "editor-button-x",
            pos.x
        );

        Mod::get()->setSavedValue<float>(
            "editor-button-y",
            pos.y
        );

        CCNode::onExit();
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) {
        auto buttonLocal =
            m_button->convertToNodeSpace(
                touch->getLocation()
            );

        auto buttonSize = m_button->getContentSize();
        auto anchor = m_button->getAnchorPoint();

        CCRect buttonRect(
            -anchor.x * buttonSize.width,
            -anchor.y * buttonSize.height,
            buttonSize.width,
            buttonSize.height
        );

        if (!buttonRect.containsPoint(buttonLocal))
            return false;

        m_dragging = true;
        m_moved = false;

        auto parent = this->getParent();

        m_touchStart =
            parent->convertToNodeSpace(
                touch->getLocation()
            );

        m_startPosition = this->getPosition();

        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) {
        if (!m_dragging)
            return;

        auto current =
            this->getParent()->convertToNodeSpace(
                touch->getLocation()
            );

        float dx = current.x - m_touchStart.x;
        float dy = current.y - m_touchStart.y;

        if (
            std::abs(dx) > m_dragThreshold ||
            std::abs(dy) > m_dragThreshold
        ) {
            m_moved = true;
        }

        if (m_moved) {
            this->setPosition({
                m_startPosition.x + dx,
                m_startPosition.y + dy
            });

            clampToScreen();
        }
    }

    void ccTouchEnded(CCTouch*, CCEvent*) {
        if (!m_dragging)
            return;

        m_dragging = false;

        if (!m_moved) {
            openGeoDecorStudio();
        }

        auto pos = this->getPosition();

        Mod::get()->setSavedValue<float>(
            "editor-button-x",
            pos.x
        );

        Mod::get()->setSavedValue<float>(
            "editor-button-y",
            pos.y
        );
    }

    void ccTouchCancelled(CCTouch*, CCEvent*) {
        m_dragging = false;
    }
};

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
