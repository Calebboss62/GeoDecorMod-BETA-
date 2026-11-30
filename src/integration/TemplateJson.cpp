#include "TemplateJson.hpp"

#include <matjson.hpp>

#include <cstdint>
#include <string>
#include <utility>

namespace geodecor {
namespace {

template <class T>
bool readRequired(
    const matjson::Value& object,
    const char* key,
    T& output
) {
    if (!object.isObject() || !object.contains(key))
        return false;
    auto converted = object[key].as<T>();
    if (!converted)
        return false;
    output = converted.unwrap();
    return true;
}

matjson::Value colorToJson(const std::optional<RGB>& color) {
    if (!color) return nullptr;
    return matjson::makeObject({
        {"r", color->r},
        {"g", color->g},
        {"b", color->b}
    });
}

bool readColor(
    const matjson::Value& value,
    std::optional<RGB>& output
) {
    if (value.isNull()) {
        output.reset();
        return true;
    }
    if (!value.isObject()) return false;

    RGB color;
    if (!readRequired(value, "r", color.r) ||
        !readRequired(value, "g", color.g) ||
        !readRequired(value, "b", color.b))
        return false;
    output = color;
    return true;
}

const char* styleName(DecorationStyle style) {
    switch (style) {
        case DecorationStyle::Modern: return "modern";
        case DecorationStyle::Glow: return "glow";
        case DecorationStyle::Tech: return "tech";
        case DecorationStyle::Simple: return "simple";
        case DecorationStyle::EffectHeavy: return "effect-heavy";
    }
    return "";
}

bool parseStyle(const std::string& value, DecorationStyle& style) {
    if (value == "modern") style = DecorationStyle::Modern;
    else if (value == "glow") style = DecorationStyle::Glow;
    else if (value == "tech") style = DecorationStyle::Tech;
    else if (value == "simple") style = DecorationStyle::Simple;
    else if (value == "effect-heavy") style = DecorationStyle::EffectHeavy;
    else return false;
    return true;
}

const char* blockSetName(BlockSet blockSet) {
    switch (blockSet) {
        case BlockSet::All: return "all";
        case BlockSet::Solid: return "solid";
        case BlockSet::Glow: return "glow";
        case BlockSet::Slopes: return "slopes";
        case BlockSet::Details: return "details";
    }
    return "";
}

bool parseBlockSet(const std::string& value, BlockSet& blockSet) {
    if (value == "all") blockSet = BlockSet::All;
    else if (value == "solid") blockSet = BlockSet::Solid;
    else if (value == "glow") blockSet = BlockSet::Glow;
    else if (value == "slopes") blockSet = BlockSet::Slopes;
    else if (value == "details") blockSet = BlockSet::Details;
    else return false;
    return true;
}

const char* intensityName(DecorationIntensity intensity) {
    switch (intensity) {
        case DecorationIntensity::Light: return "light";
        case DecorationIntensity::Medium: return "medium";
        case DecorationIntensity::Heavy: return "heavy";
    }
    return "";
}

bool parseIntensity(const std::string& value, DecorationIntensity& intensity) {
    if (value == "light") intensity = DecorationIntensity::Light;
    else if (value == "medium") intensity = DecorationIntensity::Medium;
    else if (value == "heavy") intensity = DecorationIntensity::Heavy;
    else return false;
    return true;
}

bool readTheme(const matjson::Value& value, ThemeProfile& theme) {
    if (!value.isObject() ||
        !readRequired(value, "backgroundTexture", theme.backgroundTexture) ||
        !readRequired(value, "groundTexture", theme.groundTexture) ||
        !readRequired(value, "objectCount", theme.objectCount) ||
        !readRequired(value, "width", theme.width) ||
        !readRequired(value, "height", theme.height) ||
        !readRequired(value, "objectsPer1000Units", theme.objectsPer1000Units) ||
        !readRequired(value, "averageSaturation", theme.averageSaturation) ||
        !readRequired(value, "averageLuminance", theme.averageLuminance) ||
        !readRequired(value, "visualStyle", theme.visualStyle) ||
        !readRequired(value, "density", theme.density) ||
        !readRequired(value, "atmosphere", theme.atmosphere) ||
        !readRequired(value, "glowSignal", theme.glowSignal) ||
        !readRequired(value, "explicitTriggerColorCount", theme.explicitTriggerColorCount) ||
        !readRequired(value, "glowDisabledObjectCount", theme.glowDisabledObjectCount))
        return false;

    if (!readColor(value["background"], theme.background) ||
        !readColor(value["ground"], theme.ground) ||
        !readColor(value["primary"], theme.primary) ||
        !readColor(value["secondary"], theme.secondary))
        return false;

    const auto& channels = value["mostUsedChannels"];
    if (!channels.isArray()) return false;
    auto channelValues = channels.asArray();
    if (!channelValues) return false;
    for (const auto& channelValue : channelValues.unwrap()) {
        auto channel = channelValue.as<int>();
        if (!channel) return false;
        theme.mostUsedChannels.push_back(channel.unwrap());
    }
    return true;
}

bool readSettings(const matjson::Value& value, DecorationSettings& settings) {
    if (!value.isObject()) return false;

    std::string blockSet;
    std::string style;
    std::string intensity;
    if (!readRequired(value, "blockSet", blockSet) ||
        !readRequired(value, "style", style) ||
        !readRequired(value, "intensity", intensity) ||
        !readRequired(value, "glowEnabled", settings.glowEnabled))
        return false;

    return parseBlockSet(blockSet, settings.blockSet) &&
        parseStyle(style, settings.style) &&
        parseIntensity(intensity, settings.intensity);
}

bool readAsset(const matjson::Value& value, DecorationAsset& asset) {
    if (!value.isObject()) return false;

    std::string style;
    if (!readRequired(value, "objectId", asset.objectId) ||
        !readRequired(value, "style", style) ||
        !readRequired(value, "category", asset.category) ||
        !readRequired(value, "offsetX", asset.offsetX) ||
        !readRequired(value, "offsetY", asset.offsetY) ||
        !readRequired(value, "clearanceRadius", asset.clearanceRadius) ||
        !readRequired(value, "requiresGlow", asset.requiresGlow) ||
        !readRequired(value, "imageFile", asset.imageFile))
        return false;
    return parseStyle(style, asset.style);
}

matjson::Value themeToJson(const ThemeProfile& theme) {
    matjson::Value channels = matjson::Value::array();
    for (const int channel : theme.mostUsedChannels)
        channels.push(channel);

    return matjson::makeObject({
        {"background", colorToJson(theme.background)},
        {"ground", colorToJson(theme.ground)},
        {"primary", colorToJson(theme.primary)},
        {"secondary", colorToJson(theme.secondary)},
        {"backgroundTexture", theme.backgroundTexture},
        {"groundTexture", theme.groundTexture},
        {"objectCount", static_cast<std::uint64_t>(theme.objectCount)},
        {"width", theme.width},
        {"height", theme.height},
        {"objectsPer1000Units", theme.objectsPer1000Units},
        {"averageSaturation", theme.averageSaturation},
        {"averageLuminance", theme.averageLuminance},
        {"visualStyle", theme.visualStyle},
        {"density", theme.density},
        {"atmosphere", theme.atmosphere},
        {"glowSignal", theme.glowSignal},
        {"mostUsedChannels", std::move(channels)},
        {"explicitTriggerColorCount", static_cast<std::uint64_t>(theme.explicitTriggerColorCount)},
        {"glowDisabledObjectCount", static_cast<std::uint64_t>(theme.glowDisabledObjectCount)}
    });
}

matjson::Value settingsToJson(const DecorationSettings& settings) {
    return matjson::makeObject({
        {"blockSet", blockSetName(settings.blockSet)},
        {"style", styleName(settings.style)},
        {"intensity", intensityName(settings.intensity)},
        {"glowEnabled", settings.glowEnabled}
    });
}

matjson::Value assetToJson(const DecorationAsset& asset) {
    return matjson::makeObject({
        {"objectId", asset.objectId},
        {"style", styleName(asset.style)},
        {"category", asset.category},
        {"offsetX", asset.offsetX},
        {"offsetY", asset.offsetY},
        {"clearanceRadius", asset.clearanceRadius},
        {"requiresGlow", asset.requiresGlow},
        {"imageFile", asset.imageFile}
    });
}

} // namespace

geode::Result<DecorationTemplate> parseDecorationTemplateJson(
    std::string_view json
) {
    constexpr std::size_t maxJsonBytes = 1024u * 1024u;
    if (json.empty())
        return geode::Err("Template JSON is empty.");
    if (json.size() > maxJsonBytes)
        return geode::Err("Template JSON exceeds the 1 MiB import limit.");

    auto parsed = matjson::parse(json);
    if (!parsed) {
        const auto error = parsed.unwrapErr();
        return geode::Err(
            "Invalid template JSON at byte " + std::to_string(error.offset) +
            ": " + error.message
        );
    }

    const auto& root = parsed.unwrap();
    if (!root.isObject())
        return geode::Err("Template JSON root must be an object.");

    DecorationTemplate result;
    if (!readRequired(root, "schemaVersion", result.schemaVersion) ||
        !readRequired(root, "name", result.name) ||
        !readTheme(root["theme"], result.theme) ||
        !readSettings(root["settings"], result.settings))
        return geode::Err("Template is missing a required field or has a field with the wrong type.");

    const auto& assets = root["assets"];
    if (!assets.isArray())
        return geode::Err("Template assets must be a JSON array.");

    auto assetValues = assets.asArray();
    if (!assetValues)
        return geode::Err("Template assets could not be read.");
    for (const auto& assetValue : assetValues.unwrap()) {
        DecorationAsset asset;
        if (!readAsset(assetValue, asset))
            return geode::Err("A template asset is missing a required field or has an invalid type.");
        result.assets.push_back(std::move(asset));
    }

    const auto validation = validateDecorationTemplate(result);
    if (!validation.ok)
        return geode::Err(validation.error);
    return geode::Ok(std::move(result));
}

geode::Result<std::string> serializeDecorationTemplateJson(
    const DecorationTemplate& decorationTemplate
) {
    const auto validation = validateDecorationTemplate(decorationTemplate);
    if (!validation.ok)
        return geode::Err(validation.error);

    matjson::Value assets = matjson::Value::array();
    for (const auto& asset : decorationTemplate.assets)
        assets.push(assetToJson(asset));

    auto root = matjson::makeObject({
        {"schemaVersion", decorationTemplate.schemaVersion},
        {"name", decorationTemplate.name},
        {"theme", themeToJson(decorationTemplate.theme)},
        {"settings", settingsToJson(decorationTemplate.settings)},
        {"assets", std::move(assets)}
    });
    return geode::Ok(root.dump(2));
}

} // namespace geodecor
