#pragma once

#include "../core/DecorationTemplate.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace geodecor {

// Attaches a managed, relative PNG path to one template decoration.
// Paths are validated using the same rules as asset-bundle import/export.
struct AssetCatalogResult {
    bool ok = false;
    std::string error;
};

AssetCatalogResult attachTemplateImage(
    DecorationTemplate& decorationTemplate,
    std::size_t decorationIndex,
    const std::string& relativePngPath
);

// Returns the distinct image paths referenced by the template, in first-use
// order. The result is suitable for collecting files for bundle export.
std::vector<std::string> referencedTemplateImages(
    const DecorationTemplate& decorationTemplate
);

} // namespace geodecor
