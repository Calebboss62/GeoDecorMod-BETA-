#include "../src/integration/PngAsset.hpp"
#include <cstdlib>
#include <iostream>
#include <string>

#define CHECK(x) do { if (!(x)) { std::cerr << "CHECK failed: " #x << " at " << __FILE__ << ":" << __LINE__ << "\\n"; std::exit(1); } } while (false)

static std::string fixture() {
    // Minimal PNG chunk fixture with a non-empty opaque IDAT payload. This tests
    // framing/CRCs only; it does not decode the zlib pixel stream.
    const unsigned char b[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,
        0,0,0,0x0d,'I','H','D','R',0,0,0,1,0,0,0,1,8,6,0,0,0,0x1f,0x15,0xc4,0x89,
        0,0,0,1,'I','D','A','T',0,0x28,0x38,0x7d,0xe8,
        0,0,0,0,'I','E','N','D',0xae,0x42,0x60,0x82
    };
    return std::string(reinterpret_cast<const char*>(b), sizeof(b));
}

int main() {
    using namespace geodecor;
    const auto png = fixture();
    const auto r = inspectPngHeader(png);
    CHECK(r.ok);
    CHECK(r.info.width == 1);
    CHECK(r.info.height == 1);
    CHECK(r.info.bitDepth == 8);
    CHECK(r.info.colorType == 6);
    CHECK(r.info.hasAlpha);

    auto bad = png;
    bad[0] = 'x';
    CHECK(!inspectPngHeader(bad).ok);
    bad = png;
    bad[29] ^= 1; // IHDR CRC
    CHECK(!inspectPngHeader(bad).ok);
    bad = png;
    bad[44] ^= 1; // IDAT CRC
    CHECK(!inspectPngHeader(bad).ok);
    bad = png.substr(0, png.size() - 12); // missing IEND
    CHECK(!inspectPngHeader(bad).ok);
    bad = png;
    bad.append("trailing");
    CHECK(!inspectPngHeader(bad).ok);
    bad = png;
    bad[39] = 'X'; // corrupt IDAT type/CRC
    CHECK(!inspectPngHeader(bad).ok);
    bad = png;
    bad[19] = 0x20; // oversized dimension
    CHECK(!inspectPngHeader(bad).ok);
    bad = png;
    bad[25] = 7; // invalid color type
    CHECK(!inspectPngHeader(bad).ok);
    CHECK(!inspectPngHeader(png.substr(0, 20)).ok);

    CHECK(isSafePngAssetPath("assets/glow/edge.png"));
    CHECK(isSafePngAssetPath("Assets/Block.PNG"));
    CHECK(!isSafePngAssetPath("../outside.png"));
    CHECK(!isSafePngAssetPath("assets/../../outside.png"));
    CHECK(!isSafePngAssetPath("/absolute/image.png"));
    CHECK(!isSafePngAssetPath("assets\\\\image.png"));
    CHECK(!isSafePngAssetPath("assets/image.jpg"));
    CHECK(!isSafePngAssetPath("assets//image.png"));
    CHECK(!isSafePngAssetPath("assets/./image.png"));
    std::cout << "GeoDecor PNG asset tests passed\\n";
}
