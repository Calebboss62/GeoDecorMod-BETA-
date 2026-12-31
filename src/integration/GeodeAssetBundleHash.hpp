#pragma once

#include <string>
#include <string_view>

namespace geodecor {

// Portable SHA-256 implementation; intentionally avoids SDK-version-specific crypto headers.
std::string geodeAssetSha256(std::string_view bytes);

} // namespace geodecor
