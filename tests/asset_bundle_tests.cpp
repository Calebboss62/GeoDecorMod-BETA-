#include "../src/integration/AssetBundle.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

#define CHECK(x) do { if (!(x)) { std::cerr << "CHECK failed: " #x << " at " << __FILE__ << ":" << __LINE__ << "\n"; std::exit(1); } } while (false)

static std::string pngFixture() {
    const unsigned char bytes[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,
        0,0,0,0x0d,0x49,0x48,0x44,0x52,
        0,0,0,1,0,0,0,1,8,6,0,0,0,0x1f,0x15,0xc4,0x89,
        0,0,0,1,'I','D','A','T',0,0x28,0x38,0x7d,0xe8,
        0,0,0,0,'I','E','N','D',0xae,0x42,0x60,0x82
    };
    return std::string(reinterpret_cast<const char*>(bytes), sizeof(bytes));
}

int main() {
    using namespace geodecor;
    DecorationTemplate doc;
    DecorationAsset referenced;
    referenced.objectId = 1;
    referenced.imageFile = "assets/glow/edge.png";
    doc.assets.push_back(referenced);

    const std::vector<AssetBundleFile> good{{"assets/glow/edge.png", pngFixture()}};
    const auto valid = validateAssetBundle(doc, good);
    CHECK(valid.ok);
    CHECK(valid.validatedFiles == 1);
    CHECK(valid.totalBytes == pngFixture().size());

    CHECK(!validateAssetBundle(doc, {}).ok); // missing reference
    CHECK(!validateAssetBundle(doc, {{"assets/other.png", pngFixture()}}).ok); // unreferenced
    CHECK(!validateAssetBundle(doc, {{"ASSETS/GLOW/EDGE.PNG", pngFixture()}}).ok); // Android paths are case-sensitive
    CHECK(!validateAssetBundle(doc, {{"../edge.png", pngFixture()}}).ok);
    CHECK(!validateAssetBundle(doc, {
        {"assets/glow/edge.png", pngFixture()},
        {"ASSETS/GLOW/EDGE.PNG", pngFixture()}
    }).ok); // case-insensitive duplicate
    CHECK(!validateAssetBundle(doc, {{"assets/glow/edge.png", "not png"}}).ok);
    
    std::string oversizedPng = pngFixture();
    oversizedPng.resize(8u * 1024u * 1024u + 1u, 'x');
    const auto oversized = validateAssetBundle(doc, {{"assets/glow/edge.png", oversizedPng}});
    CHECK(!oversized.ok);
    CHECK(oversized.error.find("8 MiB") != std::string::npos);

    doc.assets.push_back(referenced);
    const auto sharedImage = validateAssetBundle(doc, good);
    CHECK(sharedImage.ok); // two decorations may share one bundled PNG
    CHECK(sharedImage.validatedFiles == 1);
    CHECK(sharedImage.totalBytes == pngFixture().size());
    std::cout << "GeoDecor asset bundle tests passed\n";
}
