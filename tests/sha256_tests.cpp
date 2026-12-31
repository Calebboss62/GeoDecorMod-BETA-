#include "../src/integration/GeodeAssetBundleHash.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

int main() {
    const auto empty = geodecor::geodeAssetSha256("");
    if (empty != "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") {
        std::cerr << "SHA-256 empty-string vector failed: " << empty << '\n';
        return EXIT_FAILURE;
    }

    const auto abc = geodecor::geodeAssetSha256("abc");
    if (abc != "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") {
        std::cerr << "SHA-256 abc vector failed: " << abc << '\n';
        return EXIT_FAILURE;
    }

    const std::string multiBlock(1000, 'a');
    const auto longHash = geodecor::geodeAssetSha256(multiBlock);
    if (longHash != "41edece42d63e8d9bf515a9ba6932e1c20cbc9f5a5d134645adb5db1b9737ea3") {
        std::cerr << "SHA-256 multi-block vector failed: " << longHash << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
