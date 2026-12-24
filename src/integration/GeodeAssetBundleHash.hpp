#pragma once

#include <string>
#include <string_view>

namespace geodecor {

// Uses Geode's exported SHA-256 implementation (available in the 5.9+ SDK).
std::string geodeAssetSha256(std::string_view bytes);

} // namespace geodecor
