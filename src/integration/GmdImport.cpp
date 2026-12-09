#include "GmdImport.hpp"
#include "PlistLevelString.hpp"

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
    if (compressed.empty()) return geode::Err("Compressed level data is empty.");
    if (compressed.size() > kMaxInputBytes)
        return geode::Err("Compressed level data exceeds the 48 MiB import limit.");

    unsigned char* uncompressed = nullptr;
    const auto size = ZipUtils::ccInflateMemory(
        const_cast<unsigned char*>(reinterpret_cast<const unsigned char*>(compressed.data())),
        static_cast<unsigned long>(compressed.size()), &uncompressed);
    if (!size || !uncompressed) {
        if (uncompressed) std::free(uncompressed);
        return geode::Err("Could not decompress the level file.");
    }
    if (size > kMaxDecodedBytes) {
        std::free(uncompressed);
        return geode::Err("Decoded level data exceeds the 32 MiB analysis limit.");
    }
    std::string output(reinterpret_cast<const char*>(uncompressed),
        static_cast<std::size_t>(size));
    std::free(uncompressed);
    return geode::Ok(std::move(output));
}

bool validateInputFileSize(const std::filesystem::path& path, std::string& errorMessage) {
    std::error_code error;
    const auto status = std::filesystem::status(path, error);
    if (error || !std::filesystem::is_regular_file(status))
        errorMessage = "The selected level path is not a readable regular file.";
        return false;

    const auto size = std::filesystem::file_size(path, error);
    if (error)
        errorMessage = "Could not determine the selected level file size.";
        return false;
    if (size == 0)
        errorMessage = "The selected level file is empty.";
        return false;
    if (size > kMaxInputBytes)
        errorMessage = "Selected level file exceeds the 48 MiB import limit.";
        return false;
    return true;
}

geode::Result<std::string> readLevelPlist(
    const std::filesystem::path& path, const std::string& extension
) {
    const auto geodePath = asp::fs::Path::fromStdPath(path);
    if (extension == ".gmd") {
        auto read = file::readString(geodePath);
        if (!read) return geode::Err(read.unwrapErr().toString());
        auto contents = read.unwrap();
        if (contents.size() > kMaxInputBytes)
            return geode::Err("GMD file exceeds the 48 MiB import limit.");
        return geode::Ok(std::move(contents));
    }
    if (extension == ".lvl") {
        auto read = file::readBinary(geodePath);
        if (!read) return geode::Err(read.unwrapErr().toString());
        const auto& bytes = read.unwrap();
        return inflateBytes(std::string_view(
            reinterpret_cast<const char*>(bytes.data()), bytes.size()));
    }
    if (extension == ".gmd2") {
        auto unzip = file::Unzip::create(geodePath);
        if (!unzip) return geode::Err("Could not open GMD2 archive: " + unzip.unwrapErr());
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

} // namespace

GmdLoadResult loadGmdForAnalysis(const std::filesystem::path& path) {
    GmdLoadResult output;
    if (!validateInputFileSize(path, output.error)) {
        return output;
    }

    auto plist = readLevelPlist(path, lowerExtension(path));
    if (!plist) {
        output.error = plist.unwrapErr();
        return output;
    }

    auto extracted = extractPlistLevelString(plist.unwrap());
    if (!extracted.ok) {
        output.error = extracted.error;
        return output;
    }
    const auto& encoded = extracted.encodedLevelString;
    if (encoded.empty()) {
        output.error = "The imported level has no level string.";
        return output;
    }

    std::string decoded;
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
