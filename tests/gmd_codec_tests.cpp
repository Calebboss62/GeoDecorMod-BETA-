#include "../src/integration/GmdCodec.hpp"
#include <cstdlib>
#include <iostream>
#include <string>
#include <zlib.h>
#define CHECK(condition) do { if (!(condition)) { \
    std::cerr << __FILE__ << ':' << __LINE__ << ": CHECK failed: " \
              << #condition << '\n'; std::exit(EXIT_FAILURE); \
} } while (false)
namespace {
std::string gzip(std::string_view input) {
    z_stream stream{};
    CHECK(deflateInit2(&stream, Z_DEFAULT_COMPRESSION, Z_DEFLATED, 15 + 16, 8, Z_DEFAULT_STRATEGY) == Z_OK);
    stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(input.data()));
    stream.avail_in = static_cast<uInt>(input.size());
    std::string output;
    char buffer[4096];
    int status = Z_OK;
    while (status == Z_OK) {
        stream.next_out = reinterpret_cast<Bytef*>(buffer);
        stream.avail_out = sizeof(buffer);
        status = deflate(&stream, Z_FINISH);
        output.append(buffer, sizeof(buffer) - stream.avail_out);
    }
    deflateEnd(&stream);
    CHECK(status == Z_STREAM_END);
    return output;
}
std::string wrapK4(const std::string& value, bool oldTags = false) {
    if (oldTags) return "<plist><dict><k>root</k><d><k>k4</k><s>" + value + "</s></d></dict></plist>";
    return "<?xml version=\"1.0\"?><plist version=\"1.0\"><dict><key>root</key><dict><key>k4</key><string>" + value + "</string></dict></dict></plist>";
}
std::string getEncodedK4(const std::string& plist) {
    const auto begin = plist.find("<string>");
    const auto end = plist.find("</string>", begin);
    CHECK(begin != std::string::npos && end != std::string::npos);
    return plist.substr(begin + 8, end - begin - 8);
}
}
int main() {
    using namespace geodecor;
    const std::string inner = "kA1,1,kA6,3,kA7,2;1,1,2,0,3,0,21,1;1,899,2,100,3,50;";
    const auto encoded = encodeGmdContents(inner);
    CHECK(encoded.ok);
    CHECK(encoded.gmdContents.find("<key>k4</key>") != std::string::npos);
    const auto roundTrip = decodeGmdContents(encoded.gmdContents);
    CHECK(roundTrip.ok);
    CHECK(roundTrip.innerLevelString == inner);
    CHECK(roundTrip.document.objects.size() == 2);
    CHECK(roundTrip.document.settings.backgroundTexture == 3);
    CHECK(roundTrip.document.settings.groundTexture == 2);

    const auto older = decodeGmdContents(wrapK4(getEncodedK4(encoded.gmdContents), true));
    CHECK(older.ok);
    CHECK(older.innerLevelString == inner);
    const auto oldRaw = decodeGmdContents(inner);
    CHECK(oldRaw.ok);
    CHECK(oldRaw.innerLevelString == inner);

    const auto lvl = gzip(encoded.gmdContents);
    const auto decodedLvl = decodeGmdContents(lvl, GmdContainerFormat::CompressedLvl);
    CHECK(decodedLvl.ok);
    CHECK(decodedLvl.innerLevelString == inner);
    CHECK(!decodeGmdContents(lvl.substr(0, lvl.size() - 3),
        GmdContainerFormat::CompressedLvl).ok);

    CHECK(!decodeGmdContents("").ok);
    CHECK(!decodeGmdContents("<plist><dict><key>k4</key>").ok);
    CHECK(!decodeGmdContents(wrapK4("%%%not-base64%%%")).ok);
    CHECK(!decodeGmdContents(wrapK4("AQID")).ok);
    CHECK(!encodeGmdContents("invalid,level,data").ok);

    std::string tooMuchInput(kMaxGmdFileBytes + 1, 'x');
    const auto oversizedFile = decodeGmdContents(tooMuchInput);
    CHECK(!oversizedFile.ok);
    CHECK(oversizedFile.error.find("48 MiB") != std::string::npos);

    std::string tooMuchInflated(kMaxGmdDecodedBytes + 1, 'x');
    const auto bomb = gzip(tooMuchInflated);
    const auto oversizedOutput = decodeGmdContents(
        bomb, GmdContainerFormat::CompressedLvl);
    CHECK(!oversizedOutput.ok);
    CHECK(oversizedOutput.error.find("32 MiB") != std::string::npos);
    const auto oversizedExport = encodeGmdContents(tooMuchInflated);
    CHECK(!oversizedExport.ok);
    CHECK(oversizedExport.error.find("32 MiB") != std::string::npos);
    std::cout << "GeoDecor GMD codec tests passed\n";
    return 0;
}
