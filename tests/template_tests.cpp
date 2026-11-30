#include "DecorationTemplate.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

#define CHECK(condition) do { if (!(condition)) { \
    std::cerr << __FILE__ << ':' << __LINE__ << ": CHECK failed: " \
              << #condition << '\n'; std::exit(EXIT_FAILURE); \
} } while (false)

int main() {
    using namespace geodecor;

    DecorationTemplate value;
    value.name = "Neon City";
    value.theme.background = RGB{8, 12, 42};
    value.theme.primary = RGB{20, 220, 255};
    value.theme.averageSaturation = 0.72;
    value.theme.averageLuminance = 0.24;
    value.theme.visualStyle = "dark neon";
    value.theme.atmosphere = "dark";
    value.theme.mostUsedChannels = {1, 2, 3};
    value.settings.blockSet = BlockSet::Details;
    value.settings.style = DecorationStyle::Glow;
    value.settings.intensity = DecorationIntensity::Medium;
    value.assets.push_back({
        700, DecorationStyle::Glow, "detail",
        12.0, 28.0, 18.0, true, "assets/glow/edge.png"
    });

    CHECK(validateDecorationTemplate(value).ok);

    auto bad = value;
    bad.name = "   ";
    CHECK(!validateDecorationTemplate(bad).ok);

    bad = value;
    bad.assets[0].imageFile = "../outside.png";
    CHECK(!validateDecorationTemplate(bad).ok);

    bad = value;
    bad.assets[0].imageFile = "/absolute/image.png";
    CHECK(!validateDecorationTemplate(bad).ok);

    bad = value;
    bad.assets[0].imageFile = "assets/image.jpg";
    CHECK(!validateDecorationTemplate(bad).ok);

    bad = value;
    bad.assets[0].offsetX = std::numeric_limits<double>::infinity();
    CHECK(!validateDecorationTemplate(bad).ok);

    bad = value;
    bad.theme.primary = RGB{256, 0, 0};
    CHECK(!validateDecorationTemplate(bad).ok);

    bad = value;
    bad.theme.averageSaturation = std::numeric_limits<double>::quiet_NaN();
    CHECK(!validateDecorationTemplate(bad).ok);

    bad = value;
    bad.assets.push_back(bad.assets.front());
    CHECK(!validateDecorationTemplate(bad).ok);

    bad = value;
    bad.schemaVersion = 2;
    CHECK(!validateDecorationTemplate(bad).ok);

    std::cout << "GeoDecor template validation tests passed\n";
    return 0;
}
