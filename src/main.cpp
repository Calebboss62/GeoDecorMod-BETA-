#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/cocos/touch_dispatcher/CCTouchDelegateProtocol.h>
#include <Geode/cocos/touch_dispatcher/CCTouchDispatcher.h>
#include "core/LevelString.hpp"
#include "core/BlockDNA.hpp"
#include "core/DecorationPlanner.hpp"
#include "core/DecorationEngine.hpp"
#include "core/PlacementTransaction.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

using namespace geode::prelude;

// ============================================================
// LIVE BLOCK CATALOG POPUP
// ============================================================

class GeoDecorBlockCatalogPopup : public geode::Popup {
protected:
    bool init(
        const std::vector<geodecor::BlockDNAEntry>& entries,
        std::size_t totalObjects,
        std::size_t invalidObjects
    ) {
        if (!geode::Popup::init(360.f, 290.f))
            return false;

        this->setTitle("Live Block Catalog");

        const auto size = m_mainLayer->getContentSize();
        const auto summaryText = fmt::format(
            "{} objects  |  {} unique IDs  |  {} skipped",
            totalObjects,
            entries.size(),
            invalidObjects
        );

        auto summary = CCLabelBMFont::create(
            summaryText.c_str(),
            "bigFont.fnt"
        );
        if (summary) {
            summary->setScale(0.34f);
            summary->setAlignment(kCCTextAlignmentCenter);
            summary->setPosition({size.width / 2.f, size.height - 42.f});
            m_mainLayer->addChild(summary);
        }

        // Geode's ScrollLayer clips long lists and supports touch scrolling.
        auto scroll = geode::ScrollLayer::create(
            CCSize{size.width - 36.f, size.height - 86.f}
        );
        if (!scroll)
            return false;

        scroll->setPosition({18.f, 18.f});
        m_mainLayer->addChild(scroll);

        scroll->m_contentLayer->setContentWidth(scroll->getContentWidth());
        scroll->m_contentLayer->setLayout(
            geode::ScrollLayer::createDefaultListLayout(4.f)
        );

        if (entries.empty()) {
            auto emptyLabel = CCLabelBMFont::create(
                "No valid object IDs were found.",
                "bigFont.fnt"
            );
            if (emptyLabel) {
                emptyLabel->setScale(0.42f);
                scroll->m_contentLayer->addChild(emptyLabel);
            }
        }
        else {
            for (const auto& entry : entries) {
                const auto rowText = fmt::format(
                    "Object ID: {}    Count: {}",
                    entry.objectId,
                    entry.count
                );

                auto row = CCLabelBMFont::create(
                    rowText.c_str(),
                    "bigFont.fnt"
                );
                if (!row)
                    continue;

                row->setScale(0.42f);
                row->setAnchorPoint({0.f, 0.5f});
                scroll->m_contentLayer->addChild(row);
            }
        }

        scroll->m_contentLayer->updateLayout();

        // Keep short inventories top-aligned; longer inventories scroll from the top.
        if (scroll->m_contentLayer->getContentHeight() < scroll->getContentHeight()) {
            const float difference =
                scroll->getContentHeight() - scroll->m_contentLayer->getContentHeight();
            scroll->m_contentLayer->setContentHeight(scroll->getContentHeight());

            for (auto child : CCArrayExt<CCNode*>(scroll->m_contentLayer->getChildren())) {
                child->setPositionY(child->getPositionY() + difference);
            }
        }

        const float scrollRange = std::max(
            0.f,
            scroll->m_contentLayer->getContentHeight() - scroll->getContentHeight()
        );
        scroll->m_contentLayer->setPositionY(-scrollRange);

        return true;
    }

public:
    static GeoDecorBlockCatalogPopup* create(
        const std::vector<geodecor::BlockDNAEntry>& entries,
        std::size_t totalObjects,
        std::size_t invalidObjects
    ) {
        auto ret = new GeoDecorBlockCatalogPopup();
        if (ret && ret->init(entries, totalObjects, invalidObjects)) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// ============================================================
// GeoDecor Studio Workspace
// ============================================================

class GeoDecorTransactionStore : public CCNode {
public:
    geodecor::PlacementTransaction transaction;
    std::vector<GameObject*> objects;
    ~GeoDecorTransactionStore() override {
        for (auto object : objects) if (object) object->release();
    }
    static GeoDecorTransactionStore* create() {
        auto ret = new GeoDecorTransactionStore();
        if (ret && ret->init()) {
            ret->setID("geodecor-transaction-store");
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class GeoDecorWorkspace : public geode::Popup {
protected:
    int m_blockSet = 0;
    int m_style = 0;
    int m_intensity = 1;
    bool m_glow = true;

    CCLabelBMFont* m_status = nullptr;
    LevelEditorLayer* m_editorLayer = nullptr;
    CCNode* m_previewLayer = nullptr;
    GeoDecorTransactionStore* m_transactionStore = nullptr;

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

    bool init(LevelEditorLayer* editorLayer) {
        m_editorLayer = editorLayer;
        if (m_editorLayer && m_editorLayer->m_objectLayer) {
            auto node = m_editorLayer->m_objectLayer->getChildByID("geodecor-transaction-store");
            if (node)
                m_transactionStore = static_cast<GeoDecorTransactionStore*>(node);
            else if ((m_transactionStore = GeoDecorTransactionStore::create()))
                m_editorLayer->m_objectLayer->addChild(m_transactionStore);
        }

        if (!geode::Popup::init(360.f, 440.f))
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
            "Preview Settings",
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
            "Scan Current Level",
            menu_selector(GeoDecorWorkspace::onScanLevel)
        );

        scan->setPosition({0.f, -123.f});
        menu->addChild(scan);

        auto apply = makeButton("Apply Decorations", menu_selector(GeoDecorWorkspace::onApply));
        apply->setPosition({0.f, -157.f}); menu->addChild(apply);
        auto cancel = makeButton("Cancel Preview", menu_selector(GeoDecorWorkspace::onCancelPreview));
        cancel->setPosition({0.f, -191.f}); menu->addChild(cancel);
        auto undo = makeButton("Undo GeoDecor", menu_selector(GeoDecorWorkspace::onUndo));
        undo->setPosition({0.f, -225.f}); menu->addChild(undo);

        updateStatus();

        return true;
    }

    std::vector<geodecor::GeneratedDecoration> safeProposals() {
        std::vector<geodecor::GeneratedDecoration> out;
        if (!m_editorLayer) return out;
        auto objects = m_editorLayer->getAllObjects();
        if (!objects) return out;
        geodecor::LevelDocument level;
        std::vector<geodecor::BlockReference> refs;
        std::vector<geodecor::DecorationAsset> assets;
        std::unordered_set<int> ids, assetIds;
        for (unsigned int i=0; i<objects->count(); ++i) {
            auto o = static_cast<GameObject*>(objects->objectAtIndex(i));
            if (!o || o->m_objectID<=0) continue;
            auto p=o->getPosition();
            geodecor::LevelObject entry;
            entry.properties[1]=std::to_string(o->m_objectID);
            entry.properties[2]=std::to_string(p.x);
            entry.properties[3]=std::to_string(p.y);
            level.objects.push_back(std::move(entry));
            if(ids.insert(o->m_objectID).second)
                refs.push_back({o->m_objectID,"Editor object","solid","",{"solid"}});
            if(o->m_objectType==GameObjectType::Decoration && assetIds.insert(o->m_objectID).second)
                assets.push_back({o->m_objectID,geodecor::DecorationStyle::Modern,"detail",0.0,48.0,36.0,false,""});
        }
        geodecor::DecorationSettings s;
        s.blockSet=static_cast<geodecor::BlockSet>(m_blockSet);
        s.style=static_cast<geodecor::DecorationStyle>(m_style);
        s.intensity=static_cast<geodecor::DecorationIntensity>(m_intensity);
        s.glowEnabled=m_glow;
        auto plan=geodecor::buildDecorationPlan(level,refs,s);
        auto report=geodecor::generateDecorationProposals(level,plan,assets,36.0);
        std::vector<geodecor::PlacementRecord> occupied;
        std::vector<geodecor::PlacementRect> rects, accepted;
        for(unsigned int i=0;i<objects->count();++i){
            auto o=static_cast<GameObject*>(objects->objectAtIndex(i)); if(!o||o->m_objectID<=0) continue;
            auto p=o->getPosition(); occupied.push_back({static_cast<std::size_t>(i)+1,o->m_objectID,p.x,p.y});
            auto r=o->getObjectRect(); rects.push_back({r.origin.x,r.origin.y,r.origin.x+r.size.width,r.origin.y+r.size.height});
        }
        for(const auto& d:report.decorations){
            auto clone=GameObject::createWithKey(d.decorationObjectId); if(!clone) continue;
            clone->setPosition({static_cast<float>(d.x),static_cast<float>(d.y)});
            auto r=clone->getObjectRect();
            geodecor::PlacementRect b{r.origin.x,r.origin.y,r.origin.x+r.size.width,r.origin.y+r.size.height};
            auto barriers=rects; barriers.insert(barriers.end(),accepted.begin(),accepted.end());
            geodecor::PlacementRecord record{out.size()+100000,d.decorationObjectId,d.x,d.y};
            if(!geodecor::isSafePlacement(record,b,barriers,occupied)) continue;
            occupied.push_back(record); accepted.push_back(b); out.push_back(d);
        }
        return out;
    }

    void onCancelPreview(CCObject*) {
        if(m_previewLayer){m_previewLayer->removeFromParentAndCleanup(true);m_previewLayer=nullptr;}
    }

    void onApply(CCObject*) {
        if(!m_editorLayer) return;
        onCancelPreview(nullptr);
        std::size_t count=0;
        for(const auto& d:safeProposals()){
            auto o=m_editorLayer->createObject(d.decorationObjectId,{static_cast<float>(d.x),static_cast<float>(d.y)},true);
            if(!o) continue;
            auto p=o->getPosition();
            auto token=reinterpret_cast<std::size_t>(o);
            if(!m_transactionStore || !m_transactionStore->transaction.record({token,o->m_objectID,p.x,p.y})){m_editorLayer->removeObject(o,true);continue;}
            o->retain(); m_transactionStore->objects.push_back(o); ++count;
        }
        geode::createQuickPopup("GeoDecor Applied",fmt::format("{} decoration objects added.",count),"OK",nullptr,nullptr);
    }

    void onUndo(CCObject*) {
        if(!m_editorLayer) return;
        auto objects=m_editorLayer->getAllObjects();
        auto entries=m_transactionStore ? m_transactionStore->transaction.takeForUndo() : std::vector<geodecor::PlacementRecord>{};
        std::size_t count=0;
        for(const auto& entry:entries){
            auto o=reinterpret_cast<GameObject*>(entry.token);
            if(o&&objects&&objects->containsObject(o)){m_editorLayer->removeObject(o,true);++count;}
            if(o){o->release();if(m_transactionStore){auto it=std::find(m_transactionStore->objects.begin(),m_transactionStore->objects.end(),o);if(it!=m_transactionStore->objects.end())m_transactionStore->objects.erase(it);}}
        }
        geode::createQuickPopup("GeoDecor Undo",fmt::format("{} GeoDecor objects removed.",count),"OK",nullptr,nullptr);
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
        onCancelPreview(nullptr);
        if (!m_editorLayer || !m_editorLayer->m_objectLayer) return;
        m_previewLayer = CCNode::create();
        m_editorLayer->m_objectLayer->addChild(m_previewLayer, 1000);
        for (const auto& proposal : safeProposals()) {
            auto sprite = GameObject::createWithKey(proposal.decorationObjectId);
            if (!sprite) continue;
            sprite->setPosition({static_cast<float>(proposal.x), static_cast<float>(proposal.y)});
            sprite->setOpacity(120);
            m_previewLayer->addChild(sprite);
        }
    }

    void onPlannerStatus(CCObject*) {
        auto summary =
            "DECORATION PLANNER\n\n"
            "Planner foundation: READY\n\n"
            "Block DNA matching: IMPLEMENTED\n"
            "Reference matching: IMPLEMENTED\n"
            "Live editor scanning: READY\n"
            "Decoration proposals use existing decoration IDs.\n"
            "Preview is temporary; Apply adds editor objects.";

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

    void onScanLevel(CCObject*) {
        if (!m_editorLayer) {
            geode::createQuickPopup(
                "No Open Level",
                "Open GeoDecor Studio from inside "
                "the Geometry Dash level editor "
                "to scan a level.",
                "Back",
                nullptr,
                nullptr
            );

            return;
        }

        auto objects = m_editorLayer->getAllObjects();

        if (!objects) {
            geode::createQuickPopup(
                "Scan Failed",
                "Geometry Dash did not provide "
                "the current level object list.",
                "Back",
                nullptr,
                nullptr
            );

            return;
        }

        geodecor::LevelDocument liveLevel;
        std::size_t invalidObjects = 0;

        // Read every object in the editor.
        for (unsigned int i = 0; i < objects->count(); i++) {
            auto object = static_cast<GameObject*>(
                objects->objectAtIndex(i)
            );

            if (!object) {
                continue;
            }

            int objectId = object->m_objectID;

            if (objectId <= 0) {
                invalidObjects++;
                continue;
            }

            auto position = object->getPosition();

geodecor::LevelObject levelObject;
levelObject.properties[1] = std::to_string(objectId);
levelObject.properties[2] = std::to_string(position.x);
levelObject.properties[3] = std::to_string(position.y);

liveLevel.objects.push_back(std::move(levelObject));


        }

        // Use the shared BlockDNA analyzer for the live level inventory.
        const auto dnaReport = geodecor::analyzeBlockDNA(liveLevel);
        const std::size_t totalObjects = dnaReport.totalObjects;

        // Sort catalog entries by frequency, then by object ID.
        auto ranked = dnaReport.entries;
        std::sort(
            ranked.begin(),
            ranked.end(),
            [](const auto& a, const auto& b) {
                if (a.count != b.count)
                    return a.count > b.count;

                return a.objectId < b.objectId;
            }
        );

        // Open the full, scrollable catalog instead of truncating the scan to ten IDs.
        auto catalog = GeoDecorBlockCatalogPopup::create(
            ranked,
            totalObjects,
            invalidObjects
        );

        if (catalog) {
            catalog->show();
        }
        else {
            geode::createQuickPopup(
                "Catalog Error",
                "The Live Block Catalog could not be created.",
                "Back",
                nullptr,
                nullptr
            );
        }

        log::info(
            "GeoDecor scanned {} objects across {} unique IDs.",
            totalObjects,
            dnaReport.entries.size()
        );
    }

public:
    void onExit() override {
        onCancelPreview(nullptr);
        geode::Popup::onExit();
    }

    static GeoDecorWorkspace* create(
        LevelEditorLayer* editorLayer
    ) {
        auto ret = new GeoDecorWorkspace();

        if (ret && ret->init(editorLayer)) {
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

static void openGeoDecorStudio(
    LevelEditorLayer* editorLayer = nullptr
) {
    if (auto popup = GeoDecorWorkspace::create(editorLayer)) {
        popup->show();
    }
}

// ============================================================
// MAIN MENU BUTTON
// ============================================================

class $modify(GeoDecorStudioMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init())
            return false;

        if (auto menu = this->getChildByID("top-right-menu")) {
            auto sprite = ButtonSprite::create("GeoDecor");

            auto button = CCMenuItemSpriteExtra::create(
                sprite,
                this,
                menu_selector(GeoDecorStudioMenuLayer::onGeoDecor)
            );

            button->setID("geodecor-studio-button");

            menu->addChild(button);
            menu->updateLayout();
        }

        log::info("GeoDecor Studio loaded.");

        return true;
    }

    void onGeoDecor(CCObject*) {
        openGeoDecorStudio();
    }
};

// ============================================================
// DRAGGABLE EDITOR BUTTON
// ============================================================

class GeoDecorDraggableButton :
    public CCNode,
    public CCTargetedTouchDelegate {

protected:
    ButtonSprite* m_button = nullptr;

    LevelEditorLayer* m_editorLayer = nullptr;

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
    static GeoDecorDraggableButton* create(
        LevelEditorLayer* editorLayer
    ) {
        auto ret = new GeoDecorDraggableButton();

        if (ret && ret->init(editorLayer)) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init(LevelEditorLayer* editorLayer) {
        if (!CCNode::init())
            return false;

        m_editorLayer = editorLayer;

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
            openGeoDecorStudio(m_editorLayer);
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
// ADD BUTTON TO EDITOR
// ============================================================

class $modify(GeoDecorStudioEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer))
            return false;

        auto button =
            GeoDecorDraggableButton::create(editorLayer);

        if (button) {
            button->setID("geodecor-draggable-button");
            this->addChild(button, 1000);
        }

        return true;
    }
};
