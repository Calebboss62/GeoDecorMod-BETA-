#include "../src/integration/AssetBundleManifest.hpp"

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
    DecorationAsset asset;
    asset.objectId = 1;
    asset.imageFile = "assets/glow/edge.png";
    doc.assets.push_back(asset);

    const auto png = pngFixture();
    const std::vector<AssetBundleFile> files{{asset.imageFile, png}};
    const std::string expected = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    const AssetBundleDigestFunction knownDigest = [expected](std::string_view) {
        return expected;
    };
    const AssetBundleDigestFunction wrongDigest = [](std::string_view) {
        return std::string(64, '0');
    };

    AssetBundleManifest manifest;
    manifest.assets.push_back({asset.imageFile, png.size(), expected});

    CHECK(validateAssetBundleManifest(manifest, doc, files, knownDigest).ok);
    CHECK(!validateAssetBundleManifest(manifest, doc, files, wrongDigest).ok);
    CHECK(!validateAssetBundleManifest(manifest, doc, files, {}).ok);

    auto bad = manifest;
    bad.formatVersion = 2;
    CHECK(!validateAssetBundleManifest(bad, doc, files, knownDigest).ok);

    bad = manifest;
    bad.templatePath = "../template.json";
    CHECK(!validateAssetBundleManifest(bad, doc, files, knownDigest).ok);

    bad = manifest;
    bad.assets[0].sizeBytes++;
    CHECK(!validateAssetBundleManifest(bad, doc, files, knownDigest).ok);

    bad = manifest;
    bad.assets[0].sha256 = "not-a-digest";
    CHECK(!validateAssetBundleManifest(bad, doc, files, knownDigest).ok);

    bad = manifest;
    bad.assets[0].path = "assets/missing.png";
    CHECK(!validateAssetBundleManifest(bad, doc, files, knownDigest).ok);

    bad = manifest;
    bad.assets.push_back(bad.assets.front());
    CHECK(!validateAssetBundleManifest(bad, doc, files, knownDigest).ok);

    std::cout << "GeoDecor asset bundle manifest tests passed\n";
}
