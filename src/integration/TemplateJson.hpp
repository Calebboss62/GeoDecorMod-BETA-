#pragma once

#include "../core/DecorationTemplate.hpp"

#include <Geode/Result.hpp>

#include <string>
#include <string_view>

namespace geodecor {

// Parses and validates a versioned GeoDecor JSON template.
// This adapter uses Geode's bundled MATjson library.
geode::Result<DecorationTemplate> parseDecorationTemplateJson(
    std::string_view json
);

// Validates and serializes a template as formatted JSON.
geode::Result<std::string> serializeDecorationTemplateJson(
    const DecorationTemplate& decorationTemplate
);

} // namespace geodecor
