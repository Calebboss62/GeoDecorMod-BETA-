#include "PngAsset.hpp"
#include <algorithm>
#include <array>
#include <cctype>

namespace geodecor {
namespace {
constexpr std::size_t kMaxPngBytes = 8u * 1024u * 1024u;
constexpr std::uint32_t kMaxDimension = 4096;
constexpr std::uint64_t kMaxPixels = 16u * 1024u * 1024u;

std::uint32_t be32(const unsigned char* p) {
    return (std::uint32_t(p[0]) << 24) | (std::uint32_t(p[1]) << 16) |
        (std::uint32_t(p[2]) << 8) | std::uint32_t(p[3]);
}

std::uint32_t crc32(const unsigned char* p, std::size_t n) {
    std::uint32_t crc = 0xffffffffu;
    for (std::size_t i = 0; i < n; ++i) {
        crc ^= p[i];
        for (int b = 0; b < 8; ++b) {
            const auto mask = static_cast<std::uint32_t>(
                -static_cast<std::int32_t>(crc & 1u));
            crc = (crc >> 1) ^ (0xedb88320u & mask);
        }
    }
    return ~crc;
}

bool validDepth(std::uint8_t type, std::uint8_t depth) {
    switch (type) {
        case 0: return depth == 1 || depth == 2 || depth == 4 || depth == 8 || depth == 16;
        case 2: return depth == 8 || depth == 16;
        case 3: return depth == 1 || depth == 2 || depth == 4 || depth == 8;
        case 4: case 6: return depth == 8 || depth == 16;
        default: return false;
    }
}

bool isLetters(const unsigned char* p) {
    for (int i = 0; i < 4; ++i) {
        if (!((p[i] >= 'A' && p[i] <= 'Z') || (p[i] >= 'a' && p[i] <= 'z')))
            return false;
    }
    return true;
}
} // namespace

PngValidationResult inspectPngHeader(std::string_view bytes) {
    constexpr std::array<unsigned char, 8> sig{
        0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a
    };
    auto fail = [](const char* s) { return PngValidationResult{false, {}, s}; };
    if (bytes.size() > kMaxPngBytes) return fail("PNG exceeds the 8 MiB asset limit.");
    if (bytes.size() < 45) return fail("PNG is too short to contain IHDR, IDAT, and IEND.");
    const auto* p = reinterpret_cast<const unsigned char*>(bytes.data());
    if (!std::equal(sig.begin(), sig.end(), p)) return fail("Invalid PNG signature.");

    PngAssetInfo info;
    bool seenHeader = false;
    bool seenPalette = false;
    bool seenData = false;
    std::uint64_t compressedDataBytes = 0;
    bool dataEnded = false;
    bool seenEnd = false;
    std::size_t offset = sig.size();

    while (offset < bytes.size()) {
        if (bytes.size() - offset < 12) return fail("PNG contains a truncated chunk.");
        const std::uint32_t length = be32(p + offset);
        if (length > bytes.size() - offset - 12)
            return fail("PNG chunk length exceeds the remaining file.");
        const auto* type = p + offset + 4;
        const auto* data = p + offset + 8;
        const std::size_t crcOffset = offset + 8 + length;
        if (!isLetters(type)) return fail("PNG contains an invalid chunk type.");
        if ((type[2] & 0x20u) != 0) return fail("PNG chunk reserved bit is invalid.");
        if (crc32(type, static_cast<std::size_t>(length) + 4) != be32(p + crcOffset))
            return fail("PNG chunk checksum is invalid.");

        const bool ihdr = std::equal(type, type + 4, "IHDR");
        const bool plte = std::equal(type, type + 4, "PLTE");
        const bool idat = std::equal(type, type + 4, "IDAT");
        const bool iend = std::equal(type, type + 4, "IEND");

        if (!seenHeader) {
            if (!ihdr || length != 13) return fail("PNG must begin with a 13-byte IHDR chunk.");
            info.width = be32(data);
            info.height = be32(data + 4);
            info.bitDepth = data[8];
            info.colorType = data[9];
            info.hasAlpha = info.colorType == 4 || info.colorType == 6;
            if (!info.width || !info.height || info.width > kMaxDimension ||
                info.height > kMaxDimension ||
                std::uint64_t(info.width) * info.height > kMaxPixels)
                return fail("PNG dimensions exceed the 4096-pixel or 16-megapixel limit.");
            if (!validDepth(info.colorType, info.bitDepth))
                return fail("Invalid PNG color type and bit depth combination.");
            if (data[10] != 0 || data[11] != 0 || data[12] > 1)
                return fail("Unsupported PNG compression, filtering, or interlace value.");
            seenHeader = true;
        } else if (ihdr) {
            return fail("PNG contains more than one IHDR chunk.");
        } else if (plte) {
            if (seenPalette || seenData || length == 0 || length > 768 || length % 3 != 0 ||
                info.colorType == 0 || info.colorType == 4)
                return fail("PNG contains an invalid or misplaced PLTE chunk.");
            seenPalette = true;
        } else if (idat) {
            if (dataEnded) return fail("PNG IDAT chunks must be consecutive.");
            if (info.colorType == 3 && !seenPalette)
                return fail("Indexed PNG is missing its PLTE chunk.");
            seenData = true;
            compressedDataBytes += length;
        } else {
            if (seenData) dataEnded = true;
            const bool critical = (type[0] & 0x20u) == 0;
            const bool knownCritical = ihdr || plte || idat || iend;
            if (critical && !knownCritical)
                return fail("PNG contains an unknown critical chunk.");
        }

        offset = crcOffset + 4;
        if (iend) {
            if (length != 0 || !seenData || offset != bytes.size())
                return fail("PNG IEND is invalid or is not the final chunk.");
            seenEnd = true;
            break;
        }
    }

    if (!seenHeader || !seenData || !seenEnd)
        return fail("PNG is missing IHDR, IDAT, or IEND.");
    if (compressedDataBytes == 0)
        return fail("PNG IDAT chunks contain no image data.");
    return {true, info, {}};
}

bool isSafePngAssetPath(std::string_view path) {
    if (path.empty() || path.size() > 240 || path.front() == '/' ||
        path.front() == '\\' || path.find('\\') != std::string_view::npos ||
        path.find(':') != std::string_view::npos)
        return false;
    std::size_t start = 0;
    while (start < path.size()) {
        const auto end = path.find('/', start);
        const auto segment = path.substr(start,
            end == std::string_view::npos ? path.size() - start : end - start);
        if (segment.empty() || segment == "." || segment == "..") return false;
        if (end == std::string_view::npos) break;
        start = end + 1;
    }
    const auto dot = path.find_last_of('.');
    if (dot == std::string_view::npos) return false;
    std::string ext(path.substr(dot));
    std::transform(ext.begin(), ext.end(), ext.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext == ".png";
}
} // namespace geodecor
