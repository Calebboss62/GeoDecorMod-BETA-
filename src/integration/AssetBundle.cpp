#include "AssetBundle.hpp"

#include <algorithm>
#include <cctype>
#include <unordered_map>
#include <unordered_set>

namespace geodecor {
namespace {
constexpr std::size_t kMaxFiles = 256;
constexpr std::size_t kMaxPngBytes = 8u * 1024u * 1024u;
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
    std::unordered_set<std::string> foldedReferences;
    for (const auto& asset : decorationTemplate.assets) {
        if (asset.imageFile.empty()) continue;
        if (!isSafePngAssetPath(asset.imageFile)) {
            return fail("Template contains an unsafe PNG asset path.");
        }
        // Multiple decorations may intentionally reuse one managed image.
        // Reject case-only aliases because they are ambiguous on Android.
        if (!foldedReferences.insert(folded(asset.imageFile)).second &&
            referenced.find(asset.imageFile) == referenced.end()) {
            return fail("Template contains case-colliding PNG references.");
        }
        referenced.insert(asset.imageFile);
    }

    // Android app storage is case-sensitive. Keep exact paths for lookup,
    // while separately rejecting case-only collisions for portability.
    std::unordered_map<std::string, const AssetBundleFile*> supplied;
    std::unordered_set<std::string> foldedPaths;
    std::size_t totalBytes = 0;
    for (const auto& file : files) {
        if (!isSafePngAssetPath(file.path)) {
            return fail("Bundle contains an unsafe PNG path.");
        }
        const auto foldedPath = folded(file.path);
        if (!foldedPaths.insert(foldedPath).second) {
            return fail("Bundle contains duplicate paths (case-insensitive).");
        }
        if (!supplied.emplace(file.path, &file).second) {
            return fail("Bundle contains duplicate paths.");
        }
        if (file.bytes.size() > kMaxPngBytes) {
            return fail("An asset PNG exceeds the 8 MiB per-file limit.");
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
            return fail("A template-referenced PNG is missing from the bundle (paths are case-sensitive).");
        }
    }

    return {true, files.size(), totalBytes, {}};
}

} // namespace geodecor
