#include "../src/integration/ZipArchivePreflight.hpp"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {
void put16(std::string& s, std::uint16_t v) {
    s.push_back(static_cast<char>(v & 255));
    s.push_back(static_cast<char>((v >> 8) & 255));
}
void put32(std::string& s, std::uint32_t v) {
    put16(s, static_cast<std::uint16_t>(v));
    put16(s, static_cast<std::uint16_t>(v >> 16));
}
std::string zipWithEntries(const std::vector<std::string>& names) {
    struct Entry { std::string name; std::uint32_t offset; };
    std::string out;
    std::vector<Entry> entries;
    for (const auto& name : names) {
        const auto offset = static_cast<std::uint32_t>(out.size());
        entries.push_back({name, offset});
        put32(out, 0x04034b50); put16(out, 20); put16(out, 0); put16(out, 0);
        put16(out, 0); put16(out, 0); put32(out, 0); put32(out, 0); put32(out, 0);
        put16(out, static_cast<std::uint16_t>(name.size())); put16(out, 0); out += name;
    }
    const auto cdOffset = static_cast<std::uint32_t>(out.size());
    for (const auto& entry : entries) {
        put32(out, 0x02014b50); put16(out, 20); put16(out, 20); put16(out, 0);
        put16(out, 0); put16(out, 0); put16(out, 0); put32(out, 0);
        put32(out, 0); put32(out, 0); put16(out, static_cast<std::uint16_t>(entry.name.size()));
        put16(out, 0); put16(out, 0); put16(out, 0); put16(out, 0); put32(out, 0);
        put32(out, entry.offset); out += entry.name;
    }
    const auto cdSize = static_cast<std::uint32_t>(out.size()) - cdOffset;
    put32(out, 0x06054b50); put16(out, 0); put16(out, 0);
    put16(out, static_cast<std::uint16_t>(entries.size()));
    put16(out, static_cast<std::uint16_t>(entries.size()));
    put32(out, cdSize); put32(out, cdOffset); put16(out, 0);
    return out;
}
void check(bool condition, const char* message) {
    if (!condition) { std::cerr << message << '\n'; std::exit(1); }
}
}
int main() {
    auto valid = geodecor::preflightAssetBundleZip(zipWithEntries({"manifest.json", "template.json"}));
    check(valid.ok && valid.entries == 2, "valid manifest/template ZIP rejected");
    auto traversal = geodecor::preflightAssetBundleZip(zipWithEntries({"assets/../evil.png"}));
    check(!traversal.ok, "path traversal accepted");
    auto exactDuplicate = geodecor::preflightAssetBundleZip(zipWithEntries({"manifest.json", "manifest.json"}));
    check(!exactDuplicate.ok, "duplicate ZIP path accepted");
    auto caseCollision = geodecor::preflightAssetBundleZip(zipWithEntries({"assets/Glow.png", "assets/glow.png"}));
    check(!caseCollision.ok, "case-colliding ZIP paths accepted");
    auto bad = geodecor::preflightAssetBundleZip("not a zip");
    check(!bad.ok, "invalid ZIP accepted");
    return 0;
}
