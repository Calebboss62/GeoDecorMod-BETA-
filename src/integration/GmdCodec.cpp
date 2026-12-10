#include "GmdCodec.hpp"
#include "PlistLevelString.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <string>
#include <utility>
#include <zlib.h>
namespace geodecor {
namespace {
constexpr char kBase64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
int base64Value(unsigned char ch) {
    if (ch >= 'A' && ch <= 'Z') return ch - 'A';
    if (ch >= 'a' && ch <= 'z') return ch - 'a' + 26;
    if (ch >= '0' && ch <= '9') return ch - '0' + 52;
    if (ch == '-' || ch == '+') return 62;
    if (ch == '_' || ch == '/') return 63;
    return -1;
}
bool decodeBase64(std::string_view input, std::string& output) {
    std::string compact;
    compact.reserve(input.size());
    for (unsigned char ch : input)
        if (!std::isspace(ch)) compact.push_back(static_cast<char>(ch));
    const auto firstPad = compact.find('=');
    const std::size_t dataSize = firstPad == std::string::npos ? compact.size() : firstPad;
    const std::size_t padding = firstPad == std::string::npos ? 0 : compact.size() - firstPad;
    if (padding > 2 || (padding && compact.size() % 4 != 0) ||
        (firstPad != std::string::npos &&
         compact.find_first_not_of('=', firstPad) != std::string::npos) ||
        dataSize % 4 == 1 || (padding == 1 && dataSize % 4 != 3) ||
        (padding == 2 && dataSize % 4 != 2)) return false;
    output.clear();
    output.reserve((dataSize * 3) / 4);
    unsigned int accumulator = 0;
    unsigned int bits = 0;
    for (std::size_t i = 0; i < dataSize; ++i) {
        const int value = base64Value(static_cast<unsigned char>(compact[i]));
        if (value < 0) return false;
        accumulator = (accumulator << 6) | static_cast<unsigned int>(value);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            output.push_back(static_cast<char>((accumulator >> bits) & 0xffu));
        }
    }
    return !bits || (accumulator & ((1u << bits) - 1u)) == 0;
}
std::string encodeBase64(std::string_view input) {
    std::string output;
    output.reserve(((input.size() + 2) / 3) * 4);
    for (std::size_t i = 0; i < input.size(); i += 3) {
        const auto remaining = input.size() - i;
        const unsigned int a = static_cast<unsigned char>(input[i]);
        const unsigned int b = remaining > 1 ? static_cast<unsigned char>(input[i + 1]) : 0u;
        const unsigned int c = remaining > 2 ? static_cast<unsigned char>(input[i + 2]) : 0u;
        output.push_back(kBase64[(a >> 2) & 0x3fu]);
        output.push_back(kBase64[((a & 3u) << 4) | ((b >> 4) & 0x0fu)]);
        output.push_back(remaining > 1 ? kBase64[((b & 0x0fu) << 2) | ((c >> 6) & 3u)] : '=');
        output.push_back(remaining > 2 ? kBase64[c & 0x3fu] : '=');
    }
    return output;
}
bool inflateBounded(std::string_view compressed, std::string& output, std::string& error) {
    if (compressed.empty()) { error = "Compressed level data is empty."; return false; }
    if (compressed.size() > kMaxGmdFileBytes) {
        error = "Compressed level data exceeds the 48 MiB input limit."; return false;
    }
    z_stream stream{};
    stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(compressed.data()));
    stream.avail_in = static_cast<uInt>(compressed.size());
    if (inflateInit2(&stream, 15 + 32) != Z_OK) {
        error = "Could not initialize zlib decompression."; return false;
    }
    output.clear();
    std::array<char, 16u * 1024u> buffer{};
    int status = Z_OK;
    while (status == Z_OK) {
        stream.next_out = reinterpret_cast<Bytef*>(buffer.data());
        stream.avail_out = static_cast<uInt>(buffer.size());
        status = inflate(&stream, Z_NO_FLUSH);
        const auto produced = buffer.size() - stream.avail_out;
        if (produced > kMaxGmdDecodedBytes - std::min(output.size(), kMaxGmdDecodedBytes)) {
            inflateEnd(&stream);
            error = "Decompressed level data exceeds the 32 MiB limit."; return false;
        }
        output.append(buffer.data(), produced);
    }
    const auto remaining = stream.avail_in;
    inflateEnd(&stream);
    if (status != Z_STREAM_END) {
        error = "Compressed level data is invalid or truncated."; return false;
    }
    if (remaining != 0) { error = "Compressed level data has trailing bytes."; return false; }
    return true;
}
bool deflateBounded(std::string_view input, std::string& output) {
    if (input.size() > kMaxGmdDecodedBytes) return false;
    z_stream stream{};
    if (deflateInit2(&stream, Z_DEFAULT_COMPRESSION, Z_DEFLATED, 15, 8, Z_DEFAULT_STRATEGY) != Z_OK)
        return false;
    stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(input.data()));
    stream.avail_in = static_cast<uInt>(input.size());
    output.clear();
    std::array<char, 16u * 1024u> buffer{};
    int status = Z_OK;
    while (status == Z_OK) {
        stream.next_out = reinterpret_cast<Bytef*>(buffer.data());
        stream.avail_out = static_cast<uInt>(buffer.size());
        status = deflate(&stream, Z_FINISH);
        output.append(buffer.data(), buffer.size() - stream.avail_out);
        if (output.size() > kMaxGmdFileBytes) { deflateEnd(&stream); return false; }
    }
    deflateEnd(&stream);
    return status == Z_STREAM_END;
}
} // namespace
GmdDecodeResult decodeGmdContents(std::string_view contents, GmdContainerFormat format) {
    GmdDecodeResult result;
    if (contents.empty()) { result.error = "GMD input is empty."; return result; }
    if (contents.size() > kMaxGmdFileBytes) {
        result.error = "GMD input exceeds the 48 MiB limit."; return result;
    }
    std::string plist;
    if (format == GmdContainerFormat::CompressedLvl) {
        if (!inflateBounded(contents, plist, result.error)) return result;
    } else plist.assign(contents);
    std::replace(plist.begin(), plist.end(), '\0', ' ');
    const auto extracted = extractPlistLevelString(plist);
    if (!extracted.ok) { result.error = extracted.error; return result; }
    std::string decoded;
    if (extracted.encodedLevelString.find(',') != std::string::npos) {
        decoded = extracted.encodedLevelString;
    } else {
        std::string compressed;
        if (!decodeBase64(extracted.encodedLevelString, compressed)) {
            result.error = "The k4 level string is not valid Base64."; return result;
        }
        if (!inflateBounded(compressed, decoded, result.error)) return result;
    }
    auto parsed = parseInnerLevelString(decoded);
    if (!parsed.ok) {
        result.error = "Level parser rejected segment " + std::to_string(parsed.segment) + ": " + parsed.error;
        return result;
    }
    result.document = std::move(parsed.document);
    result.innerLevelString = std::move(decoded);
    result.ok = true;
    return result;
}
GmdEncodeResult encodeGmdContents(std::string_view innerLevelString) {
    GmdEncodeResult result;
    if (innerLevelString.empty()) { result.error = "Level string is empty."; return result; }
    if (innerLevelString.size() > kMaxGmdDecodedBytes) {
        result.error = "Level string exceeds the 32 MiB export limit."; return result;
    }
    const auto parsed = parseInnerLevelString(std::string(innerLevelString));
    if (!parsed.ok) {
        result.error = "Level parser rejected segment " + std::to_string(parsed.segment) + ": " + parsed.error;
        return result;
    }
    std::string compressed;
    if (!deflateBounded(innerLevelString, compressed)) {
        result.error = "Could not compress the level string."; return result;
    }
    const auto encoded = encodeBase64(compressed);
    result.gmdContents =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<plist version=\"1.0\" gjver=\"2.0\"><dict><key>root</key><dict>"
        "<key>k4</key><string>" + encoded +
        "</string></dict></dict></plist>\n";
    result.ok = true;
    return result;
}
} // namespace geodecor
