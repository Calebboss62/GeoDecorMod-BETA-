#include "DecorationTemplate.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <set>
#include <string_view>
#include <utility>

namespace geodecor {
namespace {

bool hasVisibleText(std::string_view value) {
    return std::any_of(value.begin(), value.end(), [](unsigned char ch) {
        return !std::isspace(ch);
    });
}

bool validColor(const std::optional<RGB>& color) {
    if (!color) return true;
    return color->r >= 0 && color->r <= 255 &&
        color->g >= 0 && color->g <= 255 &&
        color->b >= 0 && color->b <= 255;
}

bool validStyle(DecorationStyle style) {
    switch (style) {
        case DecorationStyle::Modern:
        case DecorationStyle::Glow:
        case DecorationStyle::Tech:
        case DecorationStyle::Simple:
        case DecorationStyle::EffectHeavy:
            return true;
    }
    return false;
}

bool validBlockSet(BlockSet blockSet) {
    switch (blockSet) {
        case BlockSet::All:
        case BlockSet::Solid:
        case BlockSet::Glow:
        case BlockSet::Slopes:
        case BlockSet::Details:
            return true;
    }
    return false;
}

bool validIntensity(DecorationIntensity intensity) {
    switch (intensity) {
        case DecorationIntensity::Light:
        case DecorationIntensity::Medium:
        case DecorationIntensity::Heavy:
            return true;
    }
    return false;
}

bool validPngPath(const std::string& path) {
    if (path.empty()) return true;
    if (path.size() > 180 || path.front() == '/' ||
        path.find('\\') != std::string::npos ||
        path.find(':') != std::string::npos)
        return false;

    std::size_t start = 0;
    while (start < path.size()) {
        const auto end = path.find('/', start);
        const auto length = (end == std::string::npos ? path.size() : end) - start;
        const auto segment = path.substr(start, length);
        if (segment.empty() || segment == "." || segment == "..")
            return false;
        start = end == std::string::npos ? path.size() : end + 1;
    }

    if (path.back() == '/') return false;
    std::string extension = path.substr(path.find_last_of('.') == std::string::npos
        ? path.size() : path.find_last_of('.'));
    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return extension == ".png";
}

TemplateValidationResult fail(std::string message) {
    return {false, std::move(message)};
}

} // namespace

TemplateValidationResult validateDecorationTemplate(
    const DecorationTemplate& decorationTemplate
) {
    if (decorationTemplate.schemaVersion != 1)
        return fail("Unsupported template schemaVersion; expected 1.");

    if (!hasVisibleText(decorationTemplate.name) ||
        decorationTemplate.name.size() > 64)
        return fail("Template name must contain 1-64 visible characters.");

    if (!validBlockSet(decorationTemplate.settings.blockSet))
        return fail("Template has an invalid blockSet value.");
    if (!validStyle(decorationTemplate.settings.style))
        return fail("Template has an invalid decoration style.");
    if (!validIntensity(decorationTemplate.settings.intensity))
        return fail("Template has an invalid intensity value.");

    const auto& theme = decorationTemplate.theme;
    if (!validColor(theme.background) || !validColor(theme.ground) ||
        !validColor(theme.primary) || !validColor(theme.secondary))
        return fail("Theme colors must use integer RGB components from 0 to 255.");

    if (theme.backgroundTexture < -1 || theme.groundTexture < -1)
        return fail("Theme texture IDs must be -1 (unknown) or non-negative.");

    if (!std::isfinite(theme.averageSaturation) ||
        theme.averageSaturation < 0.0 || theme.averageSaturation > 1.0 ||
        !std::isfinite(theme.averageLuminance) ||
        theme.averageLuminance < 0.0 || theme.averageLuminance > 1.0)
        return fail("Theme saturation and luminance must be finite values from 0 to 1.");

    if (!std::isfinite(theme.width) || theme.width < 0.0 ||
        !std::isfinite(theme.height) || theme.height < 0.0 ||
        !std::isfinite(theme.objectsPer1000Units) ||
        theme.objectsPer1000Units < 0.0)
        return fail("Theme dimensions and density metrics must be finite and non-negative.");

    if (theme.visualStyle.size() > 80 || theme.density.size() > 80 ||
        theme.atmosphere.size() > 80 || theme.glowSignal.size() > 160)
        return fail("Theme description fields exceed their supported length.");

    if (theme.mostUsedChannels.size() > 5)
        return fail("A theme may store at most five frequently used color channels.");

    std::set<int> channels;
    for (const int channel : theme.mostUsedChannels) {
        if (channel <= 0 || channel >= 1000 || !channels.insert(channel).second)
            return fail("Theme color channels must be unique IDs from 1 to 999.");
    }

    if (decorationTemplate.assets.size() > 256)
        return fail("A template may contain at most 256 decoration assets.");

    std::set<int> objectIds;
    for (const auto& asset : decorationTemplate.assets) {
        if (asset.objectId <= 0)
            return fail("Every decoration asset must have a positive Geometry Dash object ID.");
        if (!objectIds.insert(asset.objectId).second)
            return fail("Decoration asset object IDs must be unique within a template.");
        if (!validStyle(asset.style))
            return fail("A decoration asset has an invalid style.");
        if (!hasVisibleText(asset.category) || asset.category.size() > 32)
            return fail("Decoration asset categories must contain 1-32 visible characters.");
        if (!std::isfinite(asset.offsetX) || !std::isfinite(asset.offsetY) ||
            std::abs(asset.offsetX) > 2048.0 || std::abs(asset.offsetY) > 2048.0)
            return fail("Decoration asset offsets must be finite and within +/-2048 editor units.");
        if (!std::isfinite(asset.clearanceRadius) ||
            asset.clearanceRadius < 0.0 || asset.clearanceRadius > 512.0)
            return fail("Decoration asset clearanceRadius must be between 0 and 512.");
        if (!validPngPath(asset.imageFile))
            return fail("Custom image paths must be safe relative paths ending in .png.");
    }

    return {true, {}};
}

} // namespace geodecor
