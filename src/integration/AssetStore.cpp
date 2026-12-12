#include "AssetStore.hpp"

#include <fstream>
#include <system_error>
#include <vector>

namespace geodecor {
namespace {

bool isSymlink(const std::filesystem::path& path, std::error_code& ec) {
    const auto status = std::filesystem::symlink_status(path, ec);
    if (ec == std::errc::no_such_file_or_directory) {
        ec.clear();
        return false;
    }
    return !ec && std::filesystem::is_symlink(status);
}

bool safeTarget(
    const std::filesystem::path& root,
    std::string_view relative,
    std::filesystem::path& target,
    std::string& error
) {
    if (!isSafePngAssetPath(relative)) {
        error = "Unsafe PNG asset path.";
        return false;
    }
    std::error_code ec;
    const auto absoluteRoot = std::filesystem::absolute(root, ec).lexically_normal();
    if (ec || absoluteRoot.empty()) {
        error = "Could not resolve the asset directory.";
        return false;
    }
    if (isSymlink(absoluteRoot, ec) || ec) {
        error = "Asset directory must not be a symbolic link.";
        return false;
    }

    target = absoluteRoot;
    std::filesystem::path rel{std::string(relative)};
    for (const auto& part : rel) {
        target /= part;
        if (isSymlink(target, ec) || ec) {
            error = "Asset path contains a symbolic link.";
            return false;
        }
    }
    target = target.lexically_normal();
    auto rootIt = absoluteRoot.begin();
    auto targetIt = target.begin();
    for (; rootIt != absoluteRoot.end() && targetIt != target.end(); ++rootIt, ++targetIt) {
        if (*rootIt != *targetIt) {
            error = "Asset path escapes the managed directory.";
            return false;
        }
    }
    if (rootIt != absoluteRoot.end()) {
        error = "Asset path escapes the managed directory.";
        return false;
    }
    return true;
}

} // namespace

AssetStoreResult storePngAsset(
    const std::filesystem::path& assetRoot,
    std::string_view relativePath,
    std::string_view bytes
) {
    constexpr std::size_t maxPngBytes = 8u * 1024u * 1024u;
    if (bytes.size() > maxPngBytes)
        return {false, {}, {}, "PNG exceeds the 8 MiB asset limit."};
    const auto validation = inspectPngHeader(bytes);
    if (!validation.ok)
        return {false, {}, {}, validation.error};

    std::filesystem::path target;
    std::string error;
    if (!safeTarget(assetRoot, relativePath, target, error))
        return {false, {}, {}, std::move(error)};

    std::error_code ec;
    std::filesystem::create_directories(target.parent_path(), ec);
    if (ec) return {false, {}, {}, "Could not create the asset directory."};

    // Re-check after directory creation so an existing symlink is not followed.
    if (!safeTarget(assetRoot, relativePath, target, error))
        return {false, {}, {}, std::move(error)};
    if (std::filesystem::exists(target, ec)) {
        if (ec || !std::filesystem::is_regular_file(target, ec) || ec)
            return {false, {}, {}, "Existing asset destination is not a regular file."};
    } else if (ec) {
        return {false, {}, {}, "Could not inspect the asset destination."};
    }

    auto temporary = target;
    temporary += ".geodecor-tmp";
    if (isSymlink(temporary, ec) || ec)
        return {false, {}, {}, "Temporary asset path is not safe."};
    if (std::filesystem::exists(temporary, ec)) {
        if (ec || !std::filesystem::is_regular_file(temporary, ec) || ec)
            return {false, {}, {}, "Temporary asset destination is not a regular file."};
        std::filesystem::remove(temporary, ec);
        if (ec) return {false, {}, {}, "Could not clear a stale temporary asset."};
    }

    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output) return {false, {}, {}, "Could not open the temporary asset file."};
        output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        output.flush();
        if (!output) {
            output.close();
            std::filesystem::remove(temporary, ec);
            return {false, {}, {}, "Could not write the complete PNG asset."};
        }
    }

    std::filesystem::rename(temporary, target, ec);
    if (ec) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        return {false, {}, {}, "Could not move the validated PNG into the asset library."};
    }
    return {true, target, validation.info, {}};
}

AssetReadResult readPngAsset(
    const std::filesystem::path& assetRoot,
    std::string_view relativePath
) {
    std::filesystem::path target;
    std::string error;
    if (!safeTarget(assetRoot, relativePath, target, error))
        return {false, {}, {}, std::move(error)};

    std::error_code ec;
    if (!std::filesystem::is_regular_file(target, ec) || ec)
        return {false, {}, {}, "Managed PNG asset does not exist or is not a regular file."};
    const auto size = std::filesystem::file_size(target, ec);
    if (ec || size == 0 || size > 8u * 1024u * 1024u)
        return {false, {}, {}, "Managed PNG has an invalid file size."};

    std::string bytes(static_cast<std::size_t>(size), '\0');
    std::ifstream input(target, std::ios::binary);
    if (!input || !input.read(bytes.data(), static_cast<std::streamsize>(bytes.size())))
        return {false, {}, {}, "Could not read the complete managed PNG."};

    const auto validation = inspectPngHeader(bytes);
    if (!validation.ok)
        return {false, {}, {}, "Managed PNG failed validation: " + validation.error};
    return {true, std::move(bytes), validation.info, {}};
}

} // namespace geodecor
