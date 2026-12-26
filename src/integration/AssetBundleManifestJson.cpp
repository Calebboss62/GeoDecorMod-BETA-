#include "AssetBundleManifestJson.hpp"

#include <matjson.hpp>

#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>

namespace geodecor {
namespace {

template <class T>
bool readRequired(const matjson::Value& object, const char* key, T& output) {
    if (!object.isObject() || !object.contains(key)) return false;
    auto value = object[key].as<T>();
    if (!value) return false;
    output = value.unwrap();
    return true;
}

bool safeTemplatePath(const std::string& path) {
    return path == "template.json";
}

bool safeDigest(const std::string& value) {
    return value.size() == 64 && std::all_of(
        value.begin(), value.end(), [](unsigned char c) {
            return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        }
    );
}

bool safeAssetPath(const std::string& path) {
    if (path.empty() || path.front() == '/' || path.find('\\') != std::string::npos)
        return false;
    if (path.rfind("assets/", 0) != 0 || path.size() <= 10 ||
        path.substr(path.size() - 4) != ".png")
        return false;
    std::size_t start = 0;
    while (start < path.size()) {
        const auto end = path.find('/', start);
        const auto part = path.substr(start, end == std::string::npos ? end : end - start);
        if (part.empty() || part == "." || part == "..") return false;
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return true;
}

AssetBundleManifestResult validateStructure(const AssetBundleManifest& manifest) {
    if (manifest.formatVersion != 1)
        return {false, "Unsupported asset bundle manifest version."};
    if (!safeTemplatePath(manifest.templatePath))
        return {false, "Manifest templatePath must be template.json."};
    if (manifest.assets.size() > 256)
        return {false, "Manifest contains more than 256 assets."};

    std::string previous;
    for (const auto& entry : manifest.assets) {
        if (!safeAssetPath(entry.path))
            return {false, "Manifest contains an unsafe PNG path."};
        if (!safeDigest(entry.sha256))
            return {false, "Manifest contains an invalid SHA-256 value."};
        if (!previous.empty() && entry.path <= previous)
            return {false, "Manifest paths must be unique and sorted."};
        previous = entry.path;
        if (entry.sizeBytes > 8u * 1024u * 1024u)
            return {false, "A manifest PNG exceeds the 8 MiB per-file limit."};
    }
    return {true, {}};
}

} // namespace

geode::Result<AssetBundleManifest> parseAssetBundleManifestJson(
    std::string_view json
) {
    constexpr std::size_t maxBytes = 256u * 1024u;
    if (json.empty()) return geode::Err("Manifest JSON is empty.");
    if (json.size() > maxBytes) return geode::Err("Manifest JSON exceeds 256 KiB.");

    auto parsed = matjson::parse(json);
    if (!parsed) {
        const auto error = parsed.unwrapErr();
        return geode::Err("Invalid manifest JSON at byte " +
            std::to_string(error.offset) + ": " + error.message);
    }
    const auto& root = parsed.unwrap();
    if (!root.isObject()) return geode::Err("Manifest root must be an object.");

    AssetBundleManifest manifest;
    if (!readRequired(root, "formatVersion", manifest.formatVersion) ||
        !readRequired(root, "templatePath", manifest.templatePath))
        return geode::Err("Manifest is missing a required field or has an invalid type.");

    const auto& assets = root["assets"];
    if (!assets.isArray()) return geode::Err("Manifest assets must be an array.");
    auto values = assets.asArray();
    if (!values) return geode::Err("Manifest assets could not be read.");
    for (const auto& value : values.unwrap()) {
        AssetBundleManifestEntry entry;
        if (!readRequired(value, "path", entry.path) ||
            !readRequired(value, "sizeBytes", entry.sizeBytes) ||
            !readRequired(value, "sha256", entry.sha256))
            return geode::Err("A manifest asset entry has missing or invalid fields.");
        manifest.assets.push_back(std::move(entry));
    }

    const auto validation = validateStructure(manifest);
    if (!validation.ok) return geode::Err(validation.error);
    return geode::Ok(std::move(manifest));
}

geode::Result<std::string> serializeAssetBundleManifestJson(
    const AssetBundleManifest& manifest
) {
    const auto validation = validateStructure(manifest);
    if (!validation.ok) return geode::Err(validation.error);

    matjson::Value assets = matjson::Value::array();
    for (const auto& entry : manifest.assets) {
        assets.push(matjson::makeObject({
            {"path", entry.path},
            {"sizeBytes", entry.sizeBytes},
            {"sha256", entry.sha256}
        }));
    }
    auto root = matjson::makeObject({
        {"formatVersion", manifest.formatVersion},
        {"templatePath", manifest.templatePath},
        {"assets", std::move(assets)}
    });
    return geode::Ok(root.dump(2));
}

} // namespace geodecor
