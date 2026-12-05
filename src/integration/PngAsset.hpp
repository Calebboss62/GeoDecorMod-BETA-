#pragma once
#include <cstdint>
#include <string>
#include <string_view>
namespace geodecor {
struct PngAssetInfo { std::uint32_t width=0, height=0; std::uint8_t bitDepth=0, colorType=0; bool hasAlpha=false; };
struct PngValidationResult { bool ok=false; PngAssetInfo info; std::string error; };
// Bounded signature/IHDR/CRC validation; this is not a complete PNG decoder.
PngValidationResult inspectPngHeader(std::string_view bytes);
// Accepts normalized template-relative PNG paths only.
bool isSafePngAssetPath(std::string_view path);
}