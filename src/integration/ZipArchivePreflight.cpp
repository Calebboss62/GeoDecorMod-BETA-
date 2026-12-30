#include "ZipArchivePreflight.hpp"

#include <algorithm>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace geodecor {
namespace {
constexpr std::uint32_t kLocal = 0x04034b50;
constexpr std::uint32_t kCentral = 0x02014b50;
constexpr std::uint32_t kEnd = 0x06054b50;
constexpr std::size_t kMaxEntries = 258;
constexpr std::size_t kMaxPng = 8u * 1024u * 1024u;
constexpr std::size_t kMaxTotal = 34u * 1024u * 1024u;

std::uint16_t u16(std::string_view s, std::size_t p) {
    return static_cast<std::uint16_t>(
        static_cast<unsigned char>(s[p]) |
        (static_cast<unsigned char>(s[p + 1]) << 8));
}
std::uint32_t u32(std::string_view s, std::size_t p) {
    return static_cast<std::uint32_t>(u16(s, p)) |
        (static_cast<std::uint32_t>(u16(s, p + 2)) << 16);
}
std::string foldedName(std::string_view name) {
    std::string result(name);
    for (auto& ch : result) {
        const auto byte = static_cast<unsigned char>(ch);
        if (byte >= 'A' && byte <= 'Z') ch = static_cast<char>(byte + ('a' - 'A'));
    }
    return result;
}
bool safeName(std::string_view name) {
    if (name.empty() || name.front() == '/' || name.find('\\') != name.npos ||
        name.find(':') != name.npos) return false;
    if (name != "manifest.json" && name != "template.json" &&
        name.rfind("assets/", 0) != 0) return false;
    std::size_t start = 0;
    while (start < name.size()) {
        const auto end = name.find('/', start);
        const auto part = name.substr(start, end == name.npos ? name.size() - start : end - start);
        if (part.empty() || part == "." || part == "..") return false;
        if (end == name.npos) break;
        start = end + 1;
    }
    if (name.rfind("assets/", 0) == 0 &&
        (name.size() <= 10 || name.substr(name.size() - 4) != ".png")) return false;
    return true;
}
} // namespace

ZipPreflightResult preflightAssetBundleZip(std::string_view archive) {
    auto fail = [](const char* message) { return ZipPreflightResult{false, 0, 0, message}; };
    if (archive.size() < 22) return fail("ZIP archive is too short.");
    const auto searchStart = archive.size() > 22 + 65535 ? archive.size() - (22 + 65535) : 0;
    std::size_t eocd = archive.npos;
    for (std::size_t p = archive.size() - 22;; --p) {
        if (u32(archive, p) == kEnd && p + 22u + u16(archive, p + 20) == archive.size()) {
            eocd = p;
            break;
        }
        if (p == searchStart) break;
    }
    if (eocd == archive.npos) return fail("ZIP end-of-central-directory record is missing.");
    if (u16(archive, eocd + 4) != 0 || u16(archive, eocd + 6) != 0 ||
        u16(archive, eocd + 8) != u16(archive, eocd + 10))
        return fail("Multi-disk ZIP archives are not supported.");
    const auto count = u16(archive, eocd + 10);
    const auto cdBytes = u32(archive, eocd + 12);
    const auto cdOffset = u32(archive, eocd + 16);
    if (count == 0xffff || cdBytes == 0xffffffffu || cdOffset == 0xffffffffu)
        return fail("ZIP64 archives are not supported.");
    if (count > kMaxEntries) return fail("ZIP contains too many entries.");
    if (static_cast<std::uint64_t>(cdOffset) + cdBytes != eocd)
        return fail("ZIP central directory bounds are invalid.");

    std::size_t cursor = cdOffset;
    std::size_t total = 0;
    std::set<std::string> names;
    std::vector<std::pair<std::size_t, std::size_t>> localRanges;
    for (std::size_t i = 0; i < count; ++i) {
        if (cursor > eocd || eocd - cursor < 46 || u32(archive, cursor) != kCentral)
            return fail("ZIP central directory entry is malformed.");
        const auto flags = u16(archive, cursor + 8);
        const auto method = u16(archive, cursor + 10);
        const auto compressed = u32(archive, cursor + 20);
        const auto expanded = u32(archive, cursor + 24);
        const auto nameLen = u16(archive, cursor + 28);
        const auto extraLen = u16(archive, cursor + 30);
        const auto commentLen = u16(archive, cursor + 32);
        const auto localOffset = u32(archive, cursor + 42);
        const std::size_t record = 46u + nameLen + extraLen + commentLen;
        if (record > eocd - cursor) return fail("ZIP central directory entry exceeds its bounds.");
        const auto name = archive.substr(cursor + 46, nameLen);
        if (!safeName(name)) return fail("ZIP contains an unsafe or unexpected entry path.");
        if (!names.insert(foldedName(name)).second)
            return fail("ZIP contains duplicate or case-colliding entry paths.");
        if ((flags & 1u) != 0 || (method != 0 && method != 8))
            return fail("Encrypted or unsupported ZIP compression is not allowed.");
        if (compressed == 0xffffffffu || expanded == 0xffffffffu || localOffset == 0xffffffffu)
            return fail("ZIP64 entry is not supported.");
        if (localOffset > cdOffset || cdOffset - localOffset < 30 ||
            u32(archive, localOffset) != kLocal)
            return fail("ZIP local file header is invalid.");
        const auto localFlags = u16(archive, localOffset + 6);
        const auto localMethod = u16(archive, localOffset + 8);
        const auto localNameLen = u16(archive, localOffset + 26);
        const auto localExtraLen = u16(archive, localOffset + 28);
        const std::size_t localHeaderBytes = 30u + localNameLen + localExtraLen;
        if (localFlags != flags || localMethod != method ||
            localHeaderBytes > cdOffset - localOffset ||
            localNameLen != nameLen ||
            archive.substr(localOffset + 30, localNameLen) != name)
            return fail("ZIP local and central directory headers disagree.");
        if ((flags & 0x0008u) == 0 &&
            (u32(archive, localOffset + 14) != u32(archive, cursor + 16) ||
             u32(archive, localOffset + 18) != compressed ||
             u32(archive, localOffset + 22) != expanded))
            return fail("ZIP local CRC or sizes disagree with the central directory.");
        const auto dataOffset = static_cast<std::size_t>(localOffset) + localHeaderBytes;
        if (dataOffset > cdOffset || compressed > cdOffset - dataOffset)
            return fail("ZIP compressed entry data exceeds archive bounds.");

        // A data descriptor follows the compressed bytes when general-purpose
        // bit 3 is set. Accept the optional signature, but verify all values.
        auto entryEnd = dataOffset + compressed;
        if ((flags & 0x0008u) != 0) {
            if (entryEnd > cdOffset || cdOffset - entryEnd < 12)
                return fail("ZIP data descriptor exceeds archive bounds.");
            if (cdOffset - entryEnd >= 4 && u32(archive, entryEnd) == 0x08074b50u)
                entryEnd += 4;
            if (entryEnd > cdOffset || cdOffset - entryEnd < 12 ||
                u32(archive, entryEnd) != u32(archive, cursor + 16) ||
                u32(archive, entryEnd + 4) != compressed ||
                u32(archive, entryEnd + 8) != expanded)
                return fail("ZIP data descriptor disagrees with the central directory.");
            entryEnd += 12;
        }
        localRanges.emplace_back(localOffset, entryEnd);

        if (name.rfind("assets/", 0) == 0 && expanded > kMaxPng)
            return fail("A ZIP PNG entry exceeds 8 MiB.");
        if (name == "manifest.json" && expanded > 256u * 1024u)
            return fail("ZIP manifest exceeds 256 KiB.");
        if (name == "template.json" && expanded > 2u * 1024u * 1024u)
            return fail("ZIP template exceeds 2 MiB.");
        if (expanded > kMaxTotal - total) return fail("ZIP declared contents exceed the bundle size limit.");
        total += expanded;
        cursor += record;
    }
    if (cursor != eocd) return fail("ZIP central directory size does not match its entries.");

    // Each local header, payload and optional descriptor must occupy a
    // disjoint region before the central directory. This rejects aliasing and
    // overlapping-entry layouts before any decompression takes place.
    std::sort(localRanges.begin(), localRanges.end());
    for (std::size_t i = 1; i < localRanges.size(); ++i) {
        if (localRanges[i].first < localRanges[i - 1].second)
            return fail("ZIP local entries overlap.");
    }
    return {true, count, total, {}};
}

} // namespace geodecor
