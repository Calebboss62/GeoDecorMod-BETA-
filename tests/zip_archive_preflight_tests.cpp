#include "../src/integration/ZipArchivePreflight.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {
void put16(std::string& s, std::uint16_t v) {
    s.push_back(static_cast<char>(v & 255));
    s.push_back(static_cast<char>((v >> 8) & 255));
}
void put32(std::string& s, std::uint32_t v) {
    put16(s, static_cast<std::uint16_t>(v));
    put16(s, static_cast<std::uint16_t>(v >> 16));
}
std::string oneEntryZip(const std::string& name, std::uint32_t expanded = 4) {
    std::string out;
    put32(out, 0x04034b50); put16(out, 20); put16(out, 0); put16(out, 0);
    put16(out, 0); put16(out, 0); put32(out, 0); put32(out, 0); put32(out, expanded);
    put16(out, static_cast<std::uint16_t>(name.size())); put16(out, 0); out += name;
    const auto cdOffset = static_cast<std::uint32_t>(out.size());
    put32(out, 0x02014b50); put16(out, 20); put16(out, 20); put16(out, 0);
    put16(out, 0); put16(out, 0); put16(out, 0); put32(out, 0);
    put32(out, expanded); put32(out, expanded); put16(out, static_cast<std::uint16_t>(name.size()));
    put16(out, 0); put16(out, 0); put16(out, 0); put16(out, 0); put32(out, 0); put32(out, 0);
    out += name;
    const auto cdSize = static_cast<std::uint32_t>(out.size()) - cdOffset;
    put32(out, 0x06054b50); put16(out, 0); put16(out, 0); put16(out, 1); put16(out, 1);
    put32(out, cdSize); put32(out, cdOffset); put16(out, 0);
    return out;
}
void check(bool condition, const char* message) {
    if (!condition) { std::cerr << message << '\n'; std::exit(1); }
}
}
int main() {
    auto valid = geodecor::preflightAssetBundleZip(oneEntryZip("manifest.json"));
    check(valid.ok && valid.entries == 1, "valid manifest-only ZIP rejected");
    auto traversal = geodecor::preflightAssetBundleZip(oneEntryZip("assets/../evil.png"));
    check(!traversal.ok, "path traversal accepted");
    auto huge = geodecor::preflightAssetBundleZip(oneEntryZip("assets/huge.png", 9u * 1024u * 1024u));
    check(!huge.ok, "oversized PNG accepted");
    auto bad = geodecor::preflightAssetBundleZip("not a zip");
    check(!bad.ok, "invalid ZIP accepted");
    return 0;
}
