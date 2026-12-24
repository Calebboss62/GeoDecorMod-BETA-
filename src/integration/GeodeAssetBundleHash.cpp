#include "GeodeAssetBundleHash.hpp"

#include <Geode/utils/crypto.hpp>

namespace geodecor {

std::string geodeAssetSha256(std::string_view bytes) {
    return geode::sha256(bytes).toString();
}

} // namespace geodecor
