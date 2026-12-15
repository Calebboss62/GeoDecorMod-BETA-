#include "AssetCatalog.hpp"

#include "PngAsset.hpp"

#include <algorithm>
#include <unordered_set>

namespace geodecor {

AssetCatalogResult attachTemplateImage(
    DecorationTemplate& decorationTemplate,
    std::size_t decorationIndex,
    const std::string& relativePngPath
) {
    if (decorationIndex >= decorationTemplate.assets.size()) {
        return {false, "Decoration index is outside the template asset list."};
    }
    if (!isSafePngAssetPath(relativePngPath)) {
        return {false, "Image path must be a safe relative PNG asset path."};
    }

    for (std::size_t i = 0; i < decorationTemplate.assets.size(); ++i) {
        if (i != decorationIndex &&
            decorationTemplate.assets[i].imageFile == relativePngPath) {
            return {false, "That PNG is already assigned to another decoration."};
        }
    }

    decorationTemplate.assets[decorationIndex].imageFile = relativePngPath;
    return {true, {}};
}

std::vector<std::string> referencedTemplateImages(
    const DecorationTemplate& decorationTemplate
) {
    std::vector<std::string> paths;
    std::unordered_set<std::string> seen;
    for (const auto& asset : decorationTemplate.assets) {
        if (asset.imageFile.empty() || !isSafePngAssetPath(asset.imageFile))
            continue;
        if (seen.insert(asset.imageFile).second)
            paths.push_back(asset.imageFile);
    }
    return paths;
}

} // namespace geodecor
