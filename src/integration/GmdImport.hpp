#pragma once
#include "../core/LevelString.hpp"
#include <filesystem>
#include <string>
namespace geodecor {
struct GmdLoadResult {
    bool ok = false;
    LevelDocument document;
    std::string innerLevelString;
    std::string error;
};
GmdLoadResult loadGmdForAnalysis(const std::filesystem::path& path);
} // namespace geodecor
