#include "../src/integration/AssetCatalog.hpp"

#include <cstdlib>
#include <iostream>

#define CHECK(x) do { if (!(x)) { std::cerr << "CHECK failed: " #x << " at " << __FILE__ << ":" << __LINE__ << "\\n"; std::exit(1); } } while (false)

int main() {
    using namespace geodecor;
    DecorationTemplate doc;
    DecorationAsset first;
    first.objectId = 10;
    DecorationAsset second;
    second.objectId = 11;
    doc.assets = {first, second};

    CHECK(attachTemplateImage(doc, 0, "imports/star.png").ok);
    CHECK(doc.assets[0].imageFile == "imports/star.png");
    CHECK(!attachTemplateImage(doc, 9, "imports/other.png").ok);
    CHECK(!attachTemplateImage(doc, 1, "../star.png").ok);
    // A single imported PNG may be reused by multiple decorations.
    CHECK(attachTemplateImage(doc, 1, "imports/star.png").ok);
    CHECK(attachTemplateImage(doc, 1, "imports/halo.png").ok);

    const auto paths = referencedTemplateImages(doc);
    CHECK(paths.size() == 2);
    CHECK(paths[0] == "imports/star.png");
    CHECK(paths[1] == "imports/halo.png");

    std::cout << "GeoDecor asset catalog tests passed\\n";
}
