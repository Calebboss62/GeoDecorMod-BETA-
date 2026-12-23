#pragma once

#include "AssetBundle.hpp"

#include <cstdint>
#include <string>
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

// Validates manifest metadata against the already-read template and bundle
// files. SHA-256 values are syntax-checked here; digest verification is a
// separate operation and must happen before accepting an imported bundle.
AssetBundleManifestResult validateAssetBundleManifest(
    const AssetBundleManifest& manifest,
    const DecorationTemplate& decorationTemplate,
    const std::vector<AssetBundleFile>& files
);

} // namespace geodecor
