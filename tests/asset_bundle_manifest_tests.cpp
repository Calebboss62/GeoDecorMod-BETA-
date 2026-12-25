#include "../src/integration/AssetBundleManifest.hpp"

#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>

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
    DecorationAsset first;
    first.objectId = 1;
    first.imageFile = "assets/glow/edge.png";
    DecorationAsset second;
    second.objectId = 2;
    second.imageFile = "assets/patterns/stars.png";
    doc.assets = {first, second};

    const auto png = pngFixture();
    // Deliberately reverse input order; manifest output must be sorted.
    const std::vector<AssetBundleFile> files{
        {second.imageFile, png},
        {first.imageFile, png}
    };
    const std::string expected = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    const AssetBundleDigestFunction knownDigest = [expected](std::string_view) {
        return expected;
    };
    const AssetBundleDigestFunction wrongDigest = [](std::string_view) {
        return std::string(64, '0');
    };

    const auto built = buildAssetBundleManifest(doc, files, knownDigest);
    CHECK(built.ok);
    CHECK(built.manifest.formatVersion == 1);
    CHECK(built.manifest.templatePath == "template.json");
    CHECK(built.manifest.assets.size() == 2);
    CHECK(built.manifest.assets[0].path == "assets/glow/edge.png");
    CHECK(built.manifest.assets[1].path == "assets/patterns/stars.png");
    CHECK(built.manifest.assets[0].sizeBytes == png.size());
    CHECK(built.manifest.assets[0].sha256 == expected);
    CHECK(validateAssetBundleManifest(built.manifest, doc, files, knownDigest).ok);

    CHECK(!buildAssetBundleManifest(doc, files, {}).ok);
    const AssetBundleDigestFunction malformedDigest = [](std::string_view) {
        return std::string("bad");
    };
    CHECK(!buildAssetBundleManifest(doc, files, malformedDigest).ok);
    CHECK(!validateAssetBundleManifest(built.manifest, doc, files, wrongDigest).ok);
    CHECK(!validateAssetBundleManifest(built.manifest, doc, files, {}).ok);

    auto bad = built.manifest;
    bad.formatVersion = 2;
    CHECK(!validateAssetBundleManifest(bad, doc, files, knownDigest).ok);

    bad = built.manifest;
    bad.templatePath = "../template.json";
    CHECK(!validateAssetBundleManifest(bad, doc, files, knownDigest).ok);

    bad = built.manifest;
    bad.assets[0].sizeBytes++;
    CHECK(!validateAssetBundleManifest(bad, doc, files, knownDigest).ok);

    bad = built.manifest;
    bad.assets[0].sha256 = "not-a-digest";
    CHECK(!validateAssetBundleManifest(bad, doc, files, knownDigest).ok);

    bad = built.manifest;
    bad.assets[0].path = "assets/missing.png";
    CHECK(!validateAssetBundleManifest(bad, doc, files, knownDigest).ok);

    bad = built.manifest;
    std::swap(bad.assets[0], bad.assets[1]);
    CHECK(!validateAssetBundleManifest(bad, doc, files, knownDigest).ok);

    bad = built.manifest;
    bad.assets.push_back(bad.assets.front());
    CHECK(!validateAssetBundleManifest(bad, doc, files, knownDigest).ok);

    std::cout << "GeoDecor asset bundle manifest tests passed\n";
}
