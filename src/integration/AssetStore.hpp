#pragma once

#include "PngAsset.hpp"

#include <filesystem>
#include <string>
#include <string_view>

namespace geodecor {

struct AssetStoreResult {
    bool ok = false;
    std::filesystem::path path;
    PngAssetInfo info;
    std::string error;
};

// Stores validated PNG bytes below a caller-supplied private mod directory.
// Relative paths are normalized template paths such as "assets/glow/edge.png".
AssetStoreResult storePngAsset(
    const std::filesystem::path& assetRoot,
    std::string_view relativePath,
    std::string_view bytes
);

// Reads a managed PNG and validates its framing/CRCs again before returning it.
struct AssetReadResult {
    bool ok = false;
    std::string bytes;
    PngAssetInfo info;
    std::string error;
};
AssetReadResult readPngAsset(
    const std::filesystem::path& assetRoot,
    std::string_view relativePath
);

} // namespace geodecor
