#include "../src/integration/AssetStore.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

#define CHECK(x) do { if (!(x)) { std::cerr << "CHECK failed: " #x << " at " << __FILE__ << ":" << __LINE__ << "\n"; std::exit(1); } } while (false)

static std::string pngFixture() {
    const unsigned char bytes[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,
        0,0,0,0x0d,'I','H','D','R',0,0,0,1,0,0,0,1,8,6,0,0,0,0x1f,0x15,0xc4,0x89,
        0,0,0,1,'I','D','A','T',0,0x28,0x38,0x7d,0xe8,
        0,0,0,0,'I','E','N','D',0xae,0x42,0x60,0x82
    };
    return std::string(reinterpret_cast<const char*>(bytes), sizeof(bytes));
}

int main() {
    using namespace geodecor;
    const auto root = std::filesystem::temp_directory_path() / "geodecor-asset-store-tests";
    std::error_code ec;
    std::filesystem::remove_all(root, ec);

    const auto png = pngFixture();
    const auto stored = storePngAsset(root, "assets/glow/edge.png", png);
    CHECK(stored.ok);
    CHECK(stored.info.width == 1);
    CHECK(std::filesystem::is_regular_file(stored.path));

    const auto loaded = readPngAsset(root, "assets/glow/edge.png");
    CHECK(loaded.ok);
    CHECK(loaded.bytes == png);
    CHECK(loaded.info.height == 1);

    CHECK(!storePngAsset(root, "../escape.png", png).ok);
    CHECK(!storePngAsset(root, "assets/bad.png", "not png").ok);
    CHECK(!readPngAsset(root, "assets/missing.png").ok);

    std::filesystem::remove_all(root, ec);
    std::cout << "GeoDecor asset store tests passed\n";
}
