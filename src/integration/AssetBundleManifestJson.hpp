#pragma once

#include "AssetBundleManifest.hpp"

#include <Geode/Result.hpp>

#include <string>
#include <string_view>

namespace geodecor {

// Parses and validates the versioned manifest JSON. Structural validation is
// followed by validateAssetBundleManifest before imported bytes are accepted.
geode::Result<AssetBundleManifest> parseAssetBundleManifestJson(
    std::string_view json
);

// Serializes a validated manifest using deterministic asset ordering.
geode::Result<std::string> serializeAssetBundleManifestJson(
    const AssetBundleManifest& manifest
);

} // namespace geodecor
