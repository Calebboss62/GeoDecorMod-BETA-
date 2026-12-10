#pragma once
#include "../core/LevelString.hpp"
#include <cstddef>
#include <string>
#include <string_view>
namespace geodecor {
enum class GmdContainerFormat { GmdPlist, CompressedLvl };
struct GmdDecodeResult {
    bool ok = false;
    LevelDocument document;
    std::string innerLevelString;
    std::string error;
};
struct GmdEncodeResult {
    bool ok = false;
    std::string gmdContents;
    std::string error;
};
inline constexpr std::size_t kMaxGmdFileBytes = 48u * 1024u * 1024u;
inline constexpr std::size_t kMaxGmdDecodedBytes = 32u * 1024u * 1024u;
GmdDecodeResult decodeGmdContents(
    std::string_view contents,
    GmdContainerFormat format = GmdContainerFormat::GmdPlist
);
GmdEncodeResult encodeGmdContents(std::string_view innerLevelString);
} // namespace geodecor
