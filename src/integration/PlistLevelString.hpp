#pragma once

#include <string>
#include <string_view>

namespace geodecor {

struct PlistLevelStringResult {
    bool ok = false;
    std::string encodedLevelString;
    std::string error;
};

// Extracts the Geometry Dash k4 value from an XML plist, or accepts an
// already-extracted comma-separated inner level string. This is deliberately
// portable and does not depend on Geode or filesystem APIs.
PlistLevelStringResult extractPlistLevelString(std::string_view plist);

} // namespace geodecor
