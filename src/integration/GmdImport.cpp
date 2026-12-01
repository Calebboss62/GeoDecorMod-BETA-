#include "GmdImport.hpp"

#include <Geode/Geode.hpp>
#include <Geode/utils/base64.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/cocos/support/zip_support/ZipUtils.h>
#include <asp/fs/std.hpp>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <string>
#include <string_view>
#include <utility>

using namespace geode::prelude;

namespace geodecor {
namespace {

constexpr std::size_t kMaxInputBytes = 48u * 1024u * 1024u;
constexpr std::size_t kMaxDecodedBytes = 32u * 1024u * 1024u;

std::string lowerExtension(const std::filesystem::path& path) {
    auto extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return extension;
}

geode::Result<std::string> inflateBytes(std::string_view compressed) {
    if (compressed.empty())
        return geode::Err("Compressed level data is empty.");
    if (compressed.size() > kMaxInputBytes)
        return geode::Err("Compressed level data exceeds the 48 MiB import limit.");

    unsigned char* uncompressed = nullptr;
    const auto size = ZipUtils::ccInflateMemory(
        const_cast<unsigned char*>(reinterpret_cast<const unsigned char*>(compressed.data())),
        static_cast<unsigned long>(compressed.size()),
        &uncompressed
    );

    if (!size || !uncompressed) {
        if (uncompressed) std::free(uncompressed);
        return geode::Err("Could not decompress the level file.");
    }

    if (size > kMaxDecodedBytes) {
        std::free(uncompressed);
        return geode::Err("Decoded level data exceeds the 32 MiB analysis limit.");
    }

    std::string output(
        reinterpret_cast<const char*>(uncompressed),
        static_cast<std::size_t>(size)
    );
    std::free(uncompressed);
    return geode::Ok(std::move(output));
}

geode::Result<std::string> readLevelPlist(
    const std::filesystem::path& path,
    const std::string& extension
) {
    const auto geodePath = asp::fs::Path::fromStdPath(path);

    if (extension == ".gmd") {
        auto read = file::readString(geodePath);
        if (!read)
            return geode::Err(read.unwrapErr().toString());
        auto contents = read.unwrap();
        if (contents.size() > kMaxInputBytes)
            return geode::Err("GMD file exceeds the 48 MiB import limit.");
        return geode::Ok(std::move(contents));
    }

    if (extension == ".lvl") {
        auto read = file::readBinary(geodePath);
        if (!read)
            return geode::Err(read.unwrapErr().toString());
        const auto& bytes = read.unwrap();
        return inflateBytes(std::string_view(
            reinterpret_cast<const char*>(bytes.data()),
            bytes.size()
        ));
    }

    if (extension == ".gmd2") {
        auto unzip = file::Unzip::create(geodePath);
        if (!unzip)
            return geode::Err("Could not open GMD2 archive: " + unzip.unwrapErr());

        auto levelData = unzip.unwrap().extract("level.data");
        if (!levelData)
            return geode::Err("Could not read level.data from GMD2: " + levelData.unwrapErr());
        if (levelData.unwrap().size() > kMaxInputBytes)
            return geode::Err("GMD2 level.data exceeds the 48 MiB import limit.");

        const auto& bytes = levelData.unwrap();
        return geode::Ok(std::string(bytes.begin(), bytes.end()));
    }

    return geode::Err("Unsupported level file extension. Use .gmd, .lvl, or .gmd2.");
}

std::string trimXmlText(std::string_view value) {
    std::size_t first = 0;
    while (first < value.size() &&
        std::isspace(static_cast<unsigned char>(value[first]))) {
        ++first;
    }

    std::size_t last = value.size();
    while (last > first &&
        std::isspace(static_cast<unsigned char>(value[last - 1]))) {
        --last;
    }

    return std::string(value.substr(first, last - first));
}

void replaceXmlEntity(std::string& value, std::string_view entity,
    std::string_view replacement) {
    std::size_t position = 0;
    while ((position = value.find(entity, position)) != std::string::npos) {
        value.replace(position, entity.size(), replacement);
        position += replacement.size();
    }
}

void decodeXmlEntities(std::string& value) {
    replaceXmlEntity(value, "&amp;", "&");
    replaceXmlEntity(value, "&lt;", "<");
    replaceXmlEntity(value, "&gt;", ">");
    replaceXmlEntity(value, "&quot;", "\"");
    replaceXmlEntity(value, "&apos;", "'");
}

bool findPlistString(
    std::string_view plist,
    std::string_view key,
    std::string& output
) {
    std::size_t cursor = 0;
    while (cursor < plist.size()) {
        const auto longKey = plist.find("<key>", cursor);
        const auto shortKey = plist.find("<k>", cursor);
        if (longKey == std::string_view::npos &&
            shortKey == std::string_view::npos) {
            return false;
        }

        const bool useLongKey = shortKey == std::string_view::npos ||
            (longKey != std::string_view::npos && longKey < shortKey);
        const auto keyStart = useLongKey ? longKey : shortKey;
        const std::string_view keyOpen = useLongKey ? "<key>" : "<k>";
        const std::string_view keyClose = useLongKey ? "</key>" : "</k>";
        const auto keyTextStart = keyStart + keyOpen.size();
        const auto keyEnd = plist.find(keyClose, keyTextStart);
        if (keyEnd == std::string_view::npos)
            return false;

        const auto parsedKey = trimXmlText(
            plist.substr(keyTextStart, keyEnd - keyTextStart)
        );
        const auto afterKey = keyEnd + keyClose.size();
        cursor = afterKey;

        if (parsedKey != key)
            continue;

        const auto nextLongKey = plist.find("<key>", afterKey);
        const auto nextShortKey = plist.find("<k>", afterKey);
        auto nextKey = std::min(nextLongKey, nextShortKey);

        const auto longValue = plist.find("<string>", afterKey);
        const auto shortValue = plist.find("<s>", afterKey);
        const bool useLongValue = shortValue == std::string_view::npos ||
            (longValue != std::string_view::npos && longValue < shortValue);
        const auto valueStart = useLongValue ? longValue : shortValue;
        if (valueStart == std::string_view::npos ||
            (nextKey != std::string_view::npos && valueStart > nextKey)) {
            return false;
        }

        const std::string_view valueOpen = useLongValue ? "<string>" : "<s>";
        const std::string_view valueClose = useLongValue ? "</string>" : "</s>";
        const auto valueTextStart = valueStart + valueOpen.size();
        const auto valueEnd = plist.find(valueClose, valueTextStart);
        if (valueEnd == std::string_view::npos)
            return false;

        output = trimXmlText(
            plist.substr(valueTextStart, valueEnd - valueTextStart)
        );

        constexpr std::string_view cdataOpen = "<![CDATA[";
        constexpr std::string_view cdataClose = "]]>";
        if (output.starts_with(cdataOpen) && output.ends_with(cdataClose)) {
            output = output.substr(
                cdataOpen.size(),
                output.size() - cdataOpen.size() - cdataClose.size()
            );
        }

        decodeXmlEntities(output);
        return !output.empty();
    }

    return false;
}

geode::Result<std::string> extractEncodedLevelString(std::string plist) {
    for (auto& ch : plist) {
        if (ch == '\0') ch = ' ';
    }

    // A few exporters provide the inner comma-separated level string directly.
    if (plist.find(',') != std::string::npos &&
        plist.find("<plist") == std::string::npos &&
        plist.find("<dict") == std::string::npos)
        return geode::Ok(std::move(plist));

    if (plist.size() > kMaxInputBytes)
        return geode::Err("Level plist exceeds the 48 MiB parsing limit.");

    std::string encoded;
    if (!findPlistString(plist, "k4", encoded) || encoded.empty()) {
        return geode::Err(
            "The level plist does not contain a usable k4 level string."
        );
    }

    return geode::Ok(std::move(encoded));
}
} // namespace

GmdLoadResult loadGmdForAnalysis(const std::filesystem::path& path) {
    GmdLoadResult output;
    const auto extension = lowerExtension(path);

    auto plist = readLevelPlist(path, extension);
    if (!plist) {
        output.error = plist.unwrapErr();
        return output;
    }

    auto encodedResult = extractEncodedLevelString(plist.unwrap());
    if (!encodedResult) {
        output.error = encodedResult.unwrapErr();
        return output;
    }

    const auto& encoded = encodedResult.unwrap();
    if (encoded.empty()) {
        output.error = "The imported level has no level string.";
        return output;
    }

    std::string decoded;
    // Some tools/files provide an already-decoded inner string.
    if (encoded.find(',') != std::string::npos) {
        decoded = encoded;
    } else {
        if (encoded.size() > kMaxInputBytes) {
            output.error = "The encoded level string exceeds the 48 MiB import limit.";
            return output;
        }

        auto base64 = geode::utils::base64::decodeString(encoded);
        if (!base64) {
            output.error = "Could not Base64-decode the imported level string: " +
                base64.unwrapErr();
            return output;
        }

        auto inflated = inflateBytes(base64.unwrap());
        if (!inflated) {
            output.error = inflated.unwrapErr();
            return output;
        }
        decoded = inflated.unwrap();
    }

    auto parsed = parseInnerLevelString(decoded);
    if (!parsed.ok) {
        output.error = "Level parser rejected segment " +
            std::to_string(parsed.segment) + ": " + parsed.error;
        return output;
    }

    output.document = std::move(parsed.document);
    output.ok = true;
    return output;
}

} // namespace geodecor
