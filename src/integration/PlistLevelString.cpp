#include "PlistLevelString.hpp"

#include <algorithm>
#include <cctype>
#include <string_view>
#include <utility>

namespace geodecor {
namespace {

std::string trim(std::string_view value) {
    std::size_t first = 0;
    while (first < value.size() &&
        std::isspace(static_cast<unsigned char>(value[first]))) ++first;
    std::size_t last = value.size();
    while (last > first &&
        std::isspace(static_cast<unsigned char>(value[last - 1]))) --last;
    return std::string(value.substr(first, last - first));
}

void replaceAll(std::string& value, std::string_view from, std::string_view to) {
    std::size_t pos = 0;
    while ((pos = value.find(from, pos)) != std::string::npos) {
        value.replace(pos, from.size(), to);
        pos += to.size();
    }
}

void decodeEntities(std::string& value) {
    replaceAll(value, "&amp;", "&");
    replaceAll(value, "&lt;", "<");
    replaceAll(value, "&gt;", ">");
    replaceAll(value, "&quot;", "\"");
    replaceAll(value, "&apos;", "'");
}

bool findK4(std::string_view plist, std::string& output) {
    std::size_t cursor = 0;
    while (cursor < plist.size()) {
        const auto longKey = plist.find("<key>", cursor);
        const auto shortKey = plist.find("<k>", cursor);
        if (longKey == std::string_view::npos &&
            shortKey == std::string_view::npos) return false;

        const bool useLong = shortKey == std::string_view::npos ||
            (longKey != std::string_view::npos && longKey < shortKey);
        const auto start = useLong ? longKey : shortKey;
        const std::string_view open = useLong ? "<key>" : "<k>";
        const std::string_view close = useLong ? "</key>" : "</k>";
        const auto textStart = start + open.size();
        const auto end = plist.find(close, textStart);
        if (end == std::string_view::npos) return false;
        const auto key = trim(plist.substr(textStart, end - textStart));
        const auto after = end + close.size();
        cursor = after;
        if (key != "k4") continue;

        const auto nextLong = plist.find("<key>", after);
        const auto nextShort = plist.find("<k>", after);
        const auto nextKey = std::min(nextLong, nextShort);
        const auto longValue = plist.find("<string>", after);
        const auto shortValue = plist.find("<s>", after);
        const bool useLongValue = shortValue == std::string_view::npos ||
            (longValue != std::string_view::npos && longValue < shortValue);
        const auto valueStart = useLongValue ? longValue : shortValue;
        if (valueStart == std::string_view::npos ||
            (nextKey != std::string_view::npos && valueStart > nextKey)) return false;

        const std::string_view valueOpen = useLongValue ? "<string>" : "<s>";
        const std::string_view valueClose = useLongValue ? "</string>" : "</s>";
        const auto valueText = valueStart + valueOpen.size();
        const auto valueEnd = plist.find(valueClose, valueText);
        if (valueEnd == std::string_view::npos) return false;
        output = trim(plist.substr(valueText, valueEnd - valueText));

        constexpr std::string_view cdataOpen = "<![CDATA[";
        constexpr std::string_view cdataClose = "]]>";
        if (output.starts_with(cdataOpen) && output.ends_with(cdataClose))
            output = output.substr(cdataOpen.size(),
                output.size() - cdataOpen.size() - cdataClose.size());
        decodeEntities(output);
        return !output.empty();
    }
    return false;
}

} // namespace

PlistLevelStringResult extractPlistLevelString(std::string_view plist) {
    constexpr std::size_t maxBytes = 48u * 1024u * 1024u;
    if (plist.empty()) return {false, {}, "Plist input is empty."};
    if (plist.size() > maxBytes)
        return {false, {}, "Plist exceeds the 48 MiB parsing limit."};

    if (plist.find(',') != std::string_view::npos &&
        plist.find("<plist") == std::string_view::npos &&
        plist.find("<dict") == std::string_view::npos)
        return {true, std::string(plist), {}};

    std::string encoded;
    if (!findK4(plist, encoded))
        return {false, {}, "The level plist does not contain a usable k4 level string."};
    return {true, std::move(encoded), {}};
}

} // namespace geodecor
