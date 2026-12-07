#pragma once

#include "../core/DecorationTemplate.hpp"
#include "PngAsset.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace geodecor {

// One in-memory file selected for a template import/export operation.
// The caller owns the bytes; validation never writes to disk.
struct AssetBundleFile {
    std::string path;
    std::string bytes;
};

struct AssetBundleValidationResult {
    bool ok = false;
    std::size_t validatedFiles = 0;
    std::size_t totalBytes = 0;
    std::string error;
};

// Ensures the bundle contains exactly the safe PNG files referenced by the
// template. Limits: 256 files, 8 MiB per PNG, 32 MiB total.
AssetBundleValidationResult validateAssetBundle(
    const DecorationTemplate& decorationTemplate,
    const std::vector<AssetBundleFile>& files
);

} // namespace geodecor
