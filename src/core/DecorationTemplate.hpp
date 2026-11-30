#pragma once

#include "DecorationEngine.hpp"
#include "ThemeAnalyzer.hpp"

#include <string>
#include <vector>

namespace geodecor {

struct DecorationTemplate {
    int schemaVersion = 1;
    std::string name;
    ThemeProfile theme;
    DecorationSettings settings;
    std::vector<DecorationAsset> assets;
};

struct TemplateValidationResult {
    bool ok = false;
    std::string error;
};

TemplateValidationResult validateDecorationTemplate(
    const DecorationTemplate& decorationTemplate
);

} // namespace geodecor
