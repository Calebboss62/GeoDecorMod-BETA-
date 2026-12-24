#pragma once

#include "AssetBundle.hpp"

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace geodecor {

struct AssetBundleManifestEntry {
    std::string path;
    std::uint64_t sizeBytes = 0;
    std::string sha256;
};

struct AssetBundleManifest {
    int formatVersion = 1;
    std::string templatePath = "template.json";
    std::vector<AssetBundleManifestEntry> assets;
};

struct AssetBundleManifestResult {
    bool ok = false;
    std::string error;
};

using AssetBundleDigestFunction = std::function<std::string(std::string_view)>;

// Validates metadata and verifies each supplied file using the digest function.
// Production callers should pass geodeAssetSha256; tests can inject a known digest.
AssetBundleManifestResult validateAssetBundleManifest(
    const AssetBundleManifest& manifest,
    const DecorationTemplate& decorationTemplate,
    const std::vector<AssetBundleFile>& files,
    const AssetBundleDigestFunction& digest
);

} // namespace geodecor
