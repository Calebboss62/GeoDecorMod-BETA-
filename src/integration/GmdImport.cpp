#include "GmdImport.hpp"
#include "GmdCodec.hpp"
#include <Geode/Geode.hpp>
#include <Geode/utils/file.hpp>
#include <algorithm>
#include <cctype>
#include <system_error>
#include <utility>
using namespace geode::prelude;
namespace geodecor {
namespace {
constexpr std::uintmax_t kMaxSourceBytes = kMaxGmdFileBytes;
std::string lowerExtension(const std::filesystem::path& path) {
    auto extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return extension;
}
bool validateInputFileSize(const std::filesystem::path& path, std::string& error) {
    std::error_code ec;
    const auto status = std::filesystem::status(path, ec);
    if (ec || !std::filesystem::is_regular_file(status)) {
        error = "The selected level path is not a readable regular file.";
        return false;
    }
    const auto size = std::filesystem::file_size(path, ec);
    if (ec) {
        error = "Could not determine the selected level file size.";
        return false;
    }
    if (size == 0) {
        error = "The selected level file is empty.";
        return false;
    }
    if (size > kMaxSourceBytes) {
        error = "Selected level file exceeds the 48 MiB import limit.";
        return false;
    }
    return true;
}
}
GmdLoadResult loadGmdForAnalysis(const std::filesystem::path& path) {
    const auto extension = lowerExtension(path);
    if (extension != ".gmd" && extension != ".lvl")
        return {false, {}, {}, "Unsupported level file. Choose .gmd or .lvl."};
    std::string validationError;
    if (!validateInputFileSize(path, validationError))
        return {false, {}, {}, std::move(validationError)};

    GmdDecodeResult decoded;
    if (extension == ".gmd") {
        auto read = file::readString(path);
        if (!read) return {false, {}, {}, read.unwrapErr().toString()};
        decoded = decodeGmdContents(read.unwrap());
    } else {
        auto read = file::readBinary(path);
        if (!read) return {false, {}, {}, read.unwrapErr().toString()};
        const auto& bytes = read.unwrap();
        const std::string contents(bytes.begin(), bytes.end());
        decoded = decodeGmdContents(contents, GmdContainerFormat::CompressedLvl);
    }
    if (!decoded.ok) return {false, {}, {}, std::move(decoded.error)};
    return {true, std::move(decoded.document), std::move(decoded.innerLevelString), {}};
}
} // namespace geodecor
