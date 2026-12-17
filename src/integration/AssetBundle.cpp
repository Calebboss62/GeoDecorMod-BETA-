#include "AssetBundle.hpp"

#include <algorithm>
#include <cctype>
#include <unordered_map>
#include <unordered_set>

namespace geodecor {
namespace {
constexpr std::size_t kMaxFiles = 256;
constexpr std::size_t kMaxTotalBytes = 32u * 1024u * 1024u;

std::string folded(std::string_view value) {
    std::string result(value);
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}
} // namespace

AssetBundleValidationResult validateAssetBundle(
    const DecorationTemplate& decorationTemplate,
    const std::vector<AssetBundleFile>& files
) {
    auto fail = [](const char* message) {
        return AssetBundleValidationResult{false, 0, 0, message};
    };

    if (files.size() > kMaxFiles) {
        return fail("Asset bundle contains more than 256 files.");
    }

    std::unordered_set<std::string> referenced;
    for (const auto& asset : decorationTemplate.assets) {
        if (asset.imageFile.empty()) continue;
        if (!isSafePngAssetPath(asset.imageFile)) {
            return fail("Template contains an unsafe PNG asset path.");
        }
        // Multiple decorations may intentionally reuse one managed image.
        // Bundles contain each distinct file once, matching AssetCatalog's
        // first-use de-duplication behavior.
        referenced.insert(folded(asset.imageFile));
    }

    std::unordered_map<std::string, const AssetBundleFile*> supplied;
    std::size_t totalBytes = 0;
    for (const auto& file : files) {
        if (!isSafePngAssetPath(file.path)) {
            return fail("Bundle contains an unsafe PNG path.");
        }
        const auto key = folded(file.path);
        if (!supplied.emplace(key, &file).second) {
            return fail("Bundle contains duplicate paths (case-insensitive).");
        }
        if (file.bytes.size() > kMaxTotalBytes - totalBytes) {
            return fail("Asset bundle exceeds the 32 MiB total size limit.");
        }
        totalBytes += file.bytes.size();
        const auto png = inspectPngHeader(file.bytes);
        if (!png.ok) {
            return fail("Bundle contains a PNG with an invalid header.");
        }
    }

    if (supplied.size() != referenced.size()) {
        return fail("Bundle files do not exactly match the template PNG references.");
    }
    for (const auto& path : referenced) {
        if (supplied.find(path) == supplied.end()) {
            return fail("A template-referenced PNG is missing from the bundle.");
        }
    }

    return {true, files.size(), totalBytes, {}};
}

} // namespace geodecor
