#include "AssetBundleManifest.hpp"

#include "PngAsset.hpp"

#include <algorithm>
#include <unordered_map>
#include <unordered_set>

namespace geodecor {
namespace {
bool isSha256(std::string_view value) {
    if (value.size() != 64) return false;
    return std::all_of(value.begin(), value.end(), [](unsigned char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    });
}
} // namespace

AssetBundleManifestResult validateAssetBundleManifest(
    const AssetBundleManifest& manifest,
    const DecorationTemplate& decorationTemplate,
    const std::vector<AssetBundleFile>& files,
    const AssetBundleDigestFunction& digest
) {
    auto fail = [](const char* message) {
        return AssetBundleManifestResult{false, message};
    };

    if (!digest)
        return fail("No SHA-256 digest provider was supplied.");
    if (manifest.formatVersion != 1)
        return fail("Unsupported asset bundle manifest version.");
    if (manifest.templatePath != "template.json")
        return fail("Manifest templatePath must be template.json.");
    if (manifest.assets.size() > 256)
        return fail("Manifest contains more than 256 assets.");

    const auto bundle = validateAssetBundle(decorationTemplate, files);
    if (!bundle.ok) return fail("Asset bundle validation failed.");

    if (manifest.assets.size() != files.size())
        return fail("Manifest asset list does not match bundle file count.");

    std::unordered_map<std::string, const AssetBundleFile*> supplied;
    for (const auto& file : files)
        supplied.emplace(file.path, &file);

    std::unordered_set<std::string> seen;
    for (const auto& entry : manifest.assets) {
        if (!isSafePngAssetPath(entry.path))
            return fail("Manifest contains an unsafe PNG path.");
        if (!seen.insert(entry.path).second)
            return fail("Manifest contains a duplicate asset path.");
        if (!isSha256(entry.sha256))
            return fail("Manifest contains an invalid SHA-256 value.");

        const auto found = supplied.find(entry.path);
        if (found == supplied.end())
            return fail("Manifest references a missing bundle asset.");

        const auto& bytes = found->second->bytes;
        if (bytes.size() != entry.sizeBytes)
            return fail("Manifest asset size does not match bundle contents.");
        if (digest(std::string_view(bytes.data(), bytes.size())) != entry.sha256)
            return fail("Manifest asset SHA-256 does not match bundle contents.");
    }

    return {true, {}};
}

} // namespace geodecor
