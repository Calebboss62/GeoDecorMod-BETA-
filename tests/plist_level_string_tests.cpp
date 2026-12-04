#include "../src/integration/PlistLevelString.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

#define CHECK(expr) do { if (!(expr)) { \
    std::cerr << "CHECK failed: " #expr << " at " << __FILE__ << ":" << __LINE__ << "\n"; \
    std::exit(1); \
} } while (false)

int main() {
    {
        const std::string plist =
            "<?xml version=\"1.0\"?><plist><dict>"
            "<key>k1</key><string>Example</string>"
            "<key>k4</key><string>YWJjZA==</string>"
            "</dict></plist>";
        const auto result = geodecor::extractPlistLevelString(plist);
        CHECK(result.ok);
        CHECK(result.encodedLevelString == "YWJjZA==");
    }
    {
        const std::string plist =
            "<plist><dict><k>k4</k><s><![CDATA[QUJDRA==]]></s></dict></plist>";
        const auto result = geodecor::extractPlistLevelString(plist);
        CHECK(result.ok);
        CHECK(result.encodedLevelString == "QUJDRA==");
    }
    {
        const std::string plist =
            "<plist><dict><key>k4</key><string>A&amp;B&lt;C</string></dict></plist>";
        const auto result = geodecor::extractPlistLevelString(plist);
        CHECK(result.ok);
        CHECK(result.encodedLevelString == "A&B<C");
    }
    {
        const auto result = geodecor::extractPlistLevelString("1,2,3,4");
        CHECK(result.ok);
        CHECK(result.encodedLevelString == "1,2,3,4");
    }
    {
        const auto result = geodecor::extractPlistLevelString(
            "<plist><dict><key>k1</key><string>no level data</string></dict></plist>");
        CHECK(!result.ok);
        CHECK(!result.error.empty());
    }
    {
        const auto result = geodecor::extractPlistLevelString("");
        CHECK(!result.ok);
    }
    return 0;
}
