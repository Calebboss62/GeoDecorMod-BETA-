#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/CCLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/cocos/touch_dispatcher/CCTouchDelegateProtocol.h>
#include <Geode/cocos/touch_dispatcher/CCTouchDispatcher.h>
#include <Geode/utils/async.hpp>
#include <Geode/utils/file.hpp>
#include "core/LevelString.hpp"
#include "core/ThemeAnalyzer.hpp"
#include "core/DecorationPlanner.hpp"
#include "core/DecorationEngine.hpp"
#include "core/DecorationTemplate.hpp"
#include "integration/GmdImport.hpp"
#include "integration/GmdCodec.hpp"
#include "integration/TemplateJson.hpp"
#include "integration/AssetStore.hpp"
#include "integration/AssetCatalog.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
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
    geodecor::DecorationTemplate m_currentTemplate;
    bool m_hasReferenceTheme = false;
    std::string m_referenceLevelString;
    std::filesystem::path m_referencePath;
    std::size_t m_selectedDecorationIndex = 0;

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
        m_currentTemplate.settings.blockSet =
            static_cast<geodecor::BlockSet>(m_blockSet);
        m_currentTemplate.settings.style =
            static_cast<geodecor::DecorationStyle>(m_style);
        m_currentTemplate.settings.intensity =
            static_cast<geodecor::DecorationIntensity>(m_intensity);
        m_currentTemplate.settings.glowEnabled = m_glow;

        if (!m_status)
            return;

        const auto referenceStyle = m_hasReferenceTheme
            ? m_currentTemplate.theme.visualStyle
            : "not imported";

        auto text = fmt::format(
            "Blocks: {}   |   Glow: {}\nStyle: {}   |   Intensity: {}\nReference: {}",
            BLOCK_SETS[m_blockSet],
            m_glow ? "ON" : "OFF",
            STYLES[m_style],
            INTENSITIES[m_intensity],
            referenceStyle
        );

        m_status->setString(text.c_str());
    }

    void showMessage(const char* title, const std::string& message) {
        geode::createQuickPopup(title, message, "OK", nullptr, nullptr);
    }

    static std::string formatColor(
        const std::optional<geodecor::RGB>& color
    ) {
        if (!color)
            return "unknown";

        return fmt::format(
            "#{:02X}{:02X}{:02X}",
            color->r,
            color->g,
            color->b
        );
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
        if (!geode::Popup::init(360.f, 520.f))
            return false;

        if (m_currentTemplate.name.empty())
            m_currentTemplate.name = "My GeoDecor Theme";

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

        blocks->setPosition({-86.f, 105.f});
        menu->addChild(blocks);

        auto glow = makeButton(
            "Toggle Glow",
            menu_selector(GeoDecorWorkspace::onToggleGlow)
        );

        glow->setPosition({86.f, 105.f});
        menu->addChild(glow);

        auto style = makeButton(
            "Style: Next",
            menu_selector(GeoDecorWorkspace::onNextStyle)
        );

        style->setPosition({-86.f, 63.f});
        menu->addChild(style);

        auto intensity = makeButton(
            "Intensity: Next",
            menu_selector(GeoDecorWorkspace::onNextIntensity)
        );

        intensity->setPosition({86.f, 63.f});
        menu->addChild(intensity);

        auto preview = makeButton(
            "Preview Plan Info",
            menu_selector(GeoDecorWorkspace::onPreview)
        );

        preview->setPosition({-86.f, 21.f});
        menu->addChild(preview);

        auto planner = makeButton(
            "Decoration Planner",
            menu_selector(GeoDecorWorkspace::onPlannerStatus)
        );

        planner->setPosition({86.f, 21.f});
        menu->addChild(planner);

        // NEW: Live level scanner.
        auto scan = makeButton(
            "Live Scan: Android API Pending",
            menu_selector(GeoDecorWorkspace::onScanPending)
        );

        scan->setPosition({-86.f, -21.f});
        menu->addChild(scan);

        auto importLevel = makeButton(
            "Import Reference Level",
            menu_selector(GeoDecorWorkspace::onImportReferenceLevel)
        );
        importLevel->setPosition({86.f, -21.f});
        menu->addChild(importLevel);

        auto importTemplate = makeButton(
            "Import Template JSON",
            menu_selector(GeoDecorWorkspace::onImportTemplate)
        );
        importTemplate->setPosition({-86.f, -63.f});
        menu->addChild(importTemplate);

        auto exportTemplate = makeButton(
            "Export Template JSON",
            menu_selector(GeoDecorWorkspace::onExportTemplate)
        );
        exportTemplate->setPosition({86.f, -63.f});
        menu->addChild(exportTemplate);
        auto importPng = makeButton(
            "Import PNG Asset",
            menu_selector(GeoDecorWorkspace::onImportPngAsset)
        );
        importPng->setPosition({-86.f, -105.f});
        menu->addChild(importPng);

        auto browsePng = makeButton(
            "Browse PNG Assets",
            menu_selector(GeoDecorWorkspace::onBrowsePngAssets)
        );
        browsePng->setPosition({86.f, -105.f});
        menu->addChild(browsePng);

        auto exportGmd = makeButton(
            "Export Reference .gmd",
            menu_selector(GeoDecorWorkspace::onExportReferenceGmd)
        );
        exportGmd->setPosition({0.f, -147.f});
        menu->addChild(exportGmd);

        auto nextDecoration = makeButton(
            "Next Decoration Slot",
            menu_selector(GeoDecorWorkspace::onNextDecorationSlot)
        );
        nextDecoration->setPosition({-86.f, -189.f});
        menu->addChild(nextDecoration);

        auto assignPng = makeButton(
            "Assign PNG to Slot",
            menu_selector(GeoDecorWorkspace::onAssignPngToTemplate)
        );
        assignPng->setPosition({86.f, -189.f});
        menu->addChild(assignPng);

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
            "verified Android 2.2081 editor insertion API is available. "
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

    void onImportReferenceLevel(CCObject*) {
        file::FilePickOptions options;
        options.filters = {
            file::FilePickOptions::Filter {
                .description = "Geometry Dash level files",
                .files = { "*.gmd", "*.lvl" }
            }
        };

        async::spawn(
            file::pick(file::PickMode::OpenFile, std::move(options)),
            [self = Ref<GeoDecorWorkspace>(this)](
                Result<std::optional<std::filesystem::path>> result
            ) {
                if (!result.isOk()) {
                    self->showMessage(
                        "Level Import Failed",
                        result.unwrapErr()
                    );
                    return;
                }

                auto selectedPath = std::move(result).unwrap();
                if (!selectedPath)
                    return;

                auto imported = geodecor::loadGmdForAnalysis(*selectedPath);
                if (!imported.ok) {
                    self->showMessage("Level Import Failed", imported.error);
                    return;
                }

                self->m_referencePath = *selectedPath;
                self->m_referenceLevelString =
                    std::move(imported.innerLevelString);
                self->m_currentTemplate.theme =
                    geodecor::analyzeTheme(imported.document);
                self->m_hasReferenceTheme = true;
                self->updateStatus();

                const auto& theme = self->m_currentTemplate.theme;
                auto summary = fmt::format(
                    "Reference level analyzed without changing your saved levels.\n\n"
                    "Objects: {}\n"
                    "Visual style: {}\n"
                    "Atmosphere: {}\n"
                    "Density: {}\n"
                    "Background: {}\n"
                    "Ground: {}\n"
                    "Primary: {}\n"
                    "Secondary: {}\n"
                    "Glow signal: {}\n\n"
                    "Glow is only estimated from level data; actual sprite glow cannot be confirmed here.",
                    theme.objectCount,
                    theme.visualStyle,
                    theme.atmosphere,
                    theme.density,
                    formatColor(theme.background),
                    formatColor(theme.ground),
                    formatColor(theme.primary),
                    formatColor(theme.secondary),
                    theme.glowSignal
                );
                self->showMessage("Reference Theme Analyzed", summary);
            }
        );
    }

    void onImportTemplate(CCObject*) {
        file::FilePickOptions options;
        options.filters = {
            file::FilePickOptions::Filter {
                .description = "GeoDecor JSON templates",
                .files = { "*.json" }
            }
        };

        async::spawn(
            file::pick(file::PickMode::OpenFile, std::move(options)),
            [self = Ref<GeoDecorWorkspace>(this)](
                Result<std::optional<std::filesystem::path>> result
            ) {
                if (!result.isOk()) {
                    self->showMessage(
                        "Template Import Failed",
                        result.unwrapErr()
                    );
                    return;
                }

                auto selectedPath = std::move(result).unwrap();
                if (!selectedPath)
                    return;

                auto contents = file::readString(*selectedPath);
                if (!contents.isOk()) {
                    self->showMessage(
                        "Template Import Failed",
                        contents.unwrapErr()
                    );
                    return;
                }

                auto parsed = geodecor::parseDecorationTemplateJson(
                    contents.unwrap()
                );
                if (!parsed.isOk()) {
                    self->showMessage(
                        "Template Import Failed",
                        parsed.unwrapErr()
                    );
                    return;
                }

                self->m_currentTemplate = std::move(parsed).unwrap();
                self->m_selectedDecorationIndex = 0;
                self->m_blockSet = static_cast<int>(
                    self->m_currentTemplate.settings.blockSet
                );
                self->m_style = static_cast<int>(
                    self->m_currentTemplate.settings.style
                );
                self->m_intensity = static_cast<int>(
                    self->m_currentTemplate.settings.intensity
                );
                self->m_glow = self->m_currentTemplate.settings.glowEnabled;
                self->m_hasReferenceTheme = true;
                self->updateStatus();

                auto summary = fmt::format(
                    "Loaded template: {}\n"
                    "Decoration assets: {}\n"
                    "Reference style: {}\n\n"
                    "PNG paths are preserved as template references; PNG files are not copied by this import step.",
                    self->m_currentTemplate.name,
                    self->m_currentTemplate.assets.size(),
                    self->m_currentTemplate.theme.visualStyle
                );
                self->showMessage("Template Imported", summary);
            }
        );
    }

    void onExportTemplate(CCObject*) {
        updateStatus();

        if (m_currentTemplate.name.empty())
            m_currentTemplate.name = "My GeoDecor Theme";

        auto serialized =
            geodecor::serializeDecorationTemplateJson(m_currentTemplate);
        if (!serialized.isOk()) {
            showMessage("Template Export Failed", serialized.unwrapErr());
            return;
        }

        file::FilePickOptions options;
        options.defaultPath =
            Mod::get()->getSaveDir() / "geodecor-template.json";
        options.filters = {
            file::FilePickOptions::Filter {
                .description = "GeoDecor JSON templates",
                .files = { "*.json" }
            }
        };

        async::spawn(
            file::pick(file::PickMode::SaveFile, std::move(options)),
            [self = Ref<GeoDecorWorkspace>(this),
             json = std::move(serialized).unwrap()](
                Result<std::optional<std::filesystem::path>> result
            ) {
                if (!result.isOk()) {
                    self->showMessage(
                        "Template Export Failed",
                        result.unwrapErr()
                    );
                    return;
                }

                auto selectedPath = std::move(result).unwrap();
                if (!selectedPath)
                    return;

                auto written = file::writeStringSafe(*selectedPath, json);
                if (!written.isOk()) {
                    self->showMessage(
                        "Template Export Failed",
                        written.unwrapErr()
                    );
                    return;
                }

                self->showMessage(
                    "Template Exported",
                    "Your GeoDecor JSON template was saved successfully."
                );
            }
        );
    }

    void onImportPngAsset(CCObject*) {
        file::FilePickOptions options;
        options.filters = {
            file::FilePickOptions::Filter {
                .description = "PNG image assets",
                .files = { "*.png" }
            }
        };

        async::spawn(
            file::pick(file::PickMode::OpenFile, std::move(options)),
            [self = Ref<GeoDecorWorkspace>(this)](
                Result<std::optional<std::filesystem::path>> result
            ) {
                if (!result.isOk()) {
                    self->showMessage("PNG Import Failed", result.unwrapErr());
                    return;
                }

                auto selectedPath = std::move(result).unwrap();
                if (!selectedPath)
                    return;

                std::error_code sizeError;
                if (!std::filesystem::is_regular_file(*selectedPath, sizeError) || sizeError) {
                    self->showMessage("PNG Import Failed", "The selected path is not a regular file.");
                    return;
                }
                const auto sourceSize = std::filesystem::file_size(*selectedPath, sizeError);
                constexpr std::uintmax_t maxPngBytes = 8u * 1024u * 1024u;
                if (sizeError || sourceSize == 0 || sourceSize > maxPngBytes) {
                    self->showMessage("PNG Import Failed",
                        "The selected PNG must be non-empty and no larger than 8 MiB.");
                    return;
                }

                auto extension = selectedPath->extension().string();
                std::transform(extension.begin(), extension.end(), extension.begin(),
                    [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                if (extension != ".png") {
                    self->showMessage("PNG Import Failed", "Choose a file with a .png extension.");
                    return;
                }

                auto input = file::readBinary(*selectedPath);
                if (!input.isOk()) {
                    self->showMessage("PNG Import Failed", input.unwrapErr());
                    return;
                }

                auto bytes = std::move(input).unwrap();
                if (bytes.empty() || bytes.size() > maxPngBytes ||
                    bytes.size() != sourceSize) {
                    self->showMessage("PNG Import Failed",
                        "The file changed while being read or exceeded the 8 MiB limit.");
                    return;
                }

                auto filename = selectedPath->stem().string();
                for (auto& character : filename) {
                    const auto c = static_cast<unsigned char>(character);
                    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                          (c >= '0' && c <= '9') || c == '-' || c == '_')) {
                        character = '_';
                    }
                }
                if (filename.empty()) filename = "imported";

                const auto assetRoot = Mod::get()->getSaveDir() / "assets";
                std::string relativePath;
                for (std::size_t suffix = 0; suffix < 10000; ++suffix) {
                    const auto candidateName = suffix == 0
                        ? filename + ".png"
                        : filename + "-" + std::to_string(suffix) + ".png";
                    const auto candidate = std::filesystem::path("imports") / candidateName;
                    std::error_code existsError;
                    if (!std::filesystem::exists(assetRoot / candidate, existsError) && !existsError) {
                        relativePath = candidate.generic_string();
                        break;
                    }
                    if (existsError) {
                        self->showMessage("PNG Import Failed",
                            "Could not inspect the managed asset directory.");
                        return;
                    }
                }
                if (relativePath.empty()) {
                    self->showMessage("PNG Import Failed",
                        "Could not allocate a unique name in the asset library.");
                    return;
                }

                const std::string pngBytes(
                    reinterpret_cast<const char*>(bytes.data()),
                    bytes.size()
                );

                const auto stored = geodecor::storePngAsset(
                    Mod::get()->getSaveDir() / "assets",
                    relativePath,
                    pngBytes
                );
                if (!stored.ok) {
                    self->showMessage("PNG Import Failed", stored.error);
                    return;
                }

                const auto summary = fmt::format(
                    "PNG stored in the private GeoDecor asset directory.\\n\\n"
                    "Asset path: {}\\n"
                    "Dimensions: {} x {}\\n"
                    "File size: {} bytes\\n\\n"
                    "The file is stored but is not yet attached to a decoration object.",
                    relativePath,
                    stored.info.width,
                    stored.info.height,
                    bytes.size()
                );
                self->showMessage("PNG Asset Imported", summary);
            }
        );
    }

    void onBrowsePngAssets(CCObject*) {
        const auto assetRoot = Mod::get()->getSaveDir() / "assets";
        std::error_code ec;
        if (!std::filesystem::exists(assetRoot, ec)) {
            showMessage("PNG Asset Library",
                "No imported PNG assets yet. Use Import PNG Asset first.");
            return;
        }
        if (ec || !std::filesystem::is_directory(assetRoot, ec) || ec) {
            showMessage("PNG Asset Library",
                "The managed asset directory could not be inspected.");
            return;
        }

        std::vector<std::string> entries;
        std::size_t totalPngs = 0;
        std::filesystem::recursive_directory_iterator iterator(
            assetRoot, std::filesystem::directory_options::skip_permission_denied, ec
        );
        const std::filesystem::recursive_directory_iterator end;
        while (iterator != end && !ec) {
            const auto entry = *iterator;
            std::error_code entryError;
            if (entry.is_symlink(entryError)) {
                if (entry.is_directory(entryError))
                    iterator.disable_recursion_pending();
            } else if (!entryError && entry.is_regular_file(entryError) && !entryError) {
                auto extension = entry.path().extension().string();
                std::transform(extension.begin(), extension.end(), extension.begin(),
                    [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                if (extension == ".png") {
                    ++totalPngs;
                    if (entries.size() < 30) {
                        const auto relative = std::filesystem::relative(
                            entry.path(), assetRoot, entryError
                        );
                        if (!entryError) {
                            const auto managedPath = relative.generic_string();
                            const auto image = geodecor::readPngAsset(
                                assetRoot, managedPath
                            );
                            if (image.ok) {
                                entries.push_back(fmt::format(
                                    "{}  ({} x {}, {} bytes)",
                                    managedPath,
                                    image.info.width,
                                    image.info.height,
                                    image.bytes.size()
                                ));
                            } else {
                                entries.push_back(managedPath + "  (validation failed)");
                            }
                        }
                    }
                }
            }
            iterator.increment(ec);
        }

        if (ec) {
            showMessage("PNG Asset Library",
                "The asset directory could not be completely enumerated.");
            return;
        }
        if (totalPngs == 0) {
            showMessage("PNG Asset Library",
                "No PNG assets were found. Import a PNG to begin your library.");
            return;
        }

        std::string summary = fmt::format(
            "Managed PNG assets: {}\nShowing up to 30 entries.\n\n",
            totalPngs
        );
        for (const auto& entry : entries)
            summary += entry + "\n";
        if (totalPngs > entries.size())
            summary += fmt::format("\n{} additional file(s) not shown.",
                totalPngs - entries.size());
        summary += "\n\nThis is a read-only library view. Template assignment is the next step.";

        showMessage("PNG Asset Library", summary);
    }

    void onNextDecorationSlot(CCObject*) {
        if (m_currentTemplate.assets.empty()) {
            showMessage("No Decoration Slots",
                "Import or create a template containing at least one decoration asset first.");
            return;
        }
        m_selectedDecorationIndex =
            (m_selectedDecorationIndex + 1) % m_currentTemplate.assets.size();
        const auto& asset = m_currentTemplate.assets[m_selectedDecorationIndex];
        showMessage("Selected Decoration Slot", fmt::format(
            "Slot {} of {}\nObject ID: {}\nCurrent PNG: {}",
            m_selectedDecorationIndex + 1,
            m_currentTemplate.assets.size(),
            asset.objectId,
            asset.imageFile.empty() ? "(none)" : asset.imageFile
        ));
    }

    void onAssignPngToTemplate(CCObject*) {
        if (m_currentTemplate.assets.empty()) {
            showMessage("No Decoration Slots",
                "Import or create a template containing at least one decoration asset first.");
            return;
        }

        const auto assetRoot = Mod::get()->getSaveDir() / "assets";
        std::error_code ec;
        if (!std::filesystem::is_directory(assetRoot, ec) || ec) {
            showMessage("PNG Asset Library",
                "No managed PNG library was found. Import a PNG asset first.");
            return;
        }

        file::FilePickOptions options;
        options.defaultPath = assetRoot;
        options.filters = {
            file::FilePickOptions::Filter {
                .description = "Managed PNG assets",
                .files = { "*.png" }
            }
        };

        async::spawn(
            file::pick(file::PickMode::OpenFile, std::move(options)),
            [self = Ref<GeoDecorWorkspace>(this), assetRoot](
                Result<std::optional<std::filesystem::path>> result
            ) {
                if (!result.isOk()) {
                    self->showMessage("PNG Assignment Failed", result.unwrapErr());
                    return;
                }

                auto selectedPath = std::move(result).unwrap();
                if (!selectedPath)
                    return;

                std::error_code relativeError;
                const auto relative = std::filesystem::relative(
                    *selectedPath, assetRoot, relativeError
                );
                if (relativeError || relative.empty() || relative.is_absolute()) {
                    self->showMessage("PNG Assignment Failed",
                        "Choose an image from GeoDecor's managed asset directory.");
                    return;
                }

                const auto relativePath = relative.generic_string();
                const auto image = geodecor::readPngAsset(assetRoot, relativePath);
                if (!image.ok) {
                    self->showMessage("PNG Assignment Failed", image.error);
                    return;
                }

                const auto attached = geodecor::attachTemplateImage(
                    self->m_currentTemplate,
                    self->m_selectedDecorationIndex,
                    relativePath
                );
                if (!attached.ok) {
                    self->showMessage("PNG Assignment Failed", attached.error);
                    return;
                }

                self->showMessage("PNG Assigned",
                    fmt::format(
                        "Assigned {} to decoration slot {}.\n\n"
                        "Export Template JSON to save this reference.",
                        relativePath,
                        self->m_selectedDecorationIndex + 1
                    ));
            }
        );
    }

    // ========================================================
    // LIVE LEVEL SCANNER
    // ========================================================

    void onExportReferenceGmd(CCObject*) {
        if (!m_hasReferenceTheme || m_referenceLevelString.empty()) {
            showMessage("No Reference Level",
                "Import a reference level before exporting its level data.");
            return;
        }
        file::FilePickOptions options;
        options.defaultPath = std::filesystem::path("GeoDecor-Reference.gmd");
        options.filters = {
            file::FilePickOptions::Filter{
                .description = "Geometry Dash GMD files",
                .files = {"*.gmd"}
            }
        };
        async::spawn(
            file::pick(file::PickMode::SaveFile, std::move(options)),
            [self = Ref<GeoDecorWorkspace>(this)](
                Result<std::optional<std::filesystem::path>> result
            ) {
                if (!result.isOk()) {
                    self->showMessage("GMD Export Failed", result.unwrapErr());
                    return;
                }
                auto destination = std::move(result).unwrap();
                if (!destination) return;
                if (destination->lexically_normal() ==
                    self->m_referencePath.lexically_normal()) {
                    self->showMessage("GMD Export Failed",
                        "Choose a different path so the reference remains unchanged.");
                    return;
                }
                const auto encoded = geodecor::encodeGmdContents(
                    self->m_referenceLevelString);
                if (!encoded.ok) {
                    self->showMessage("GMD Export Failed", encoded.error);
                    return;
                }
                auto written = file::writeStringSafe(
                    *destination, encoded.gmdContents);
                if (!written) {
                    self->showMessage("GMD Export Failed", written.unwrapErr());
                    return;
                }
                self->showMessage("GMD Exported",
                    "The analyzed level string was exported. This minimal GMD "
                    "does not include original name, creator, description, or song metadata.");
            }
        );
    }

    void onScanPending(CCObject*) {
        geode::createQuickPopup(
            "Live Scan Deferred",
            "A compatible Android 2.2081 object-list route has not yet been verified. "
            "Calling undocumented editor methods would not be safe to assume. "
            "Live object inventory remains disabled until the target SDK bindings "
            "and runtime behavior are checked. Your level is not changed.",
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

        if (ret && ret->init()) {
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

// The lifecycle hook is intentionally kept separate from editor object access.
// Its exact availability and behavior must be verified against the 2.2081
// Android64 bindings before relying on it for editor modifications.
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
