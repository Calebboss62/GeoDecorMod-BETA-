#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace geodecor {

struct ZipPreflightResult {
    bool ok = false;
    std::size_t entries = 0;
    std::size_t declaredUncompressedBytes = 0;
    std::string error;
};

// Inspects ZIP central-directory metadata without decompressing or allocating
// entry contents. Call this before Geode's in-memory Unzip extraction.
ZipPreflightResult preflightAssetBundleZip(std::string_view archive);

} // namespace geodecor
