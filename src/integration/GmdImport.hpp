#pragma once

#include "../core/LevelString.hpp"

#include <filesystem>
#include <string>

namespace geodecor {

struct GmdLoadResult {
    bool ok = false;
    LevelDocument document;
    std::string error;
};

// Reads .gmd plist, compressed .lvl, or .gmd2 ZIP data without a third-party
// Geode mod dependency, then extracts and decodes the k4 level string.
GmdLoadResult loadGmdForAnalysis(const std::filesystem::path& path);

} // namespace geodecor
