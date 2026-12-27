cmake_minimum_required(VERSION 3.29)
project(GeoDecorStudio VERSION 0.2.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
find_package(ZLIB REQUIRED)
if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK!")
endif()
message(STATUS "Found Geode SDK: $ENV{GEODE_SDK}")
add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)
add_library(${PROJECT_NAME} SHARED
    src/main.cpp
    src/core/LevelString.cpp
    src/core/ThemeAnalyzer.cpp
    src/core/BlockDNA.cpp
    src/core/DecorationPlanner.cpp
    src/core/DecorationEngine.cpp
    src/core/DecorationTemplate.cpp
    src/core/PlacementTransaction.cpp
    src/integration/GmdImport.cpp
    src/integration/GmdCodec.cpp
    src/integration/PlistLevelString.cpp
    src/integration/TemplateJson.cpp
    src/integration/PngAsset.cpp
    src/integration/AssetBundle.cpp
    src/integration/AssetBundleManifest.cpp
    src/integration/AssetBundleManifestJson.cpp
    src/integration/ZipArchivePreflight.cpp
    src/integration/GeodeAssetBundleHash.cpp
    src/integration/AssetStore.cpp
    src/integration/AssetCatalog.cpp
)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_link_libraries(${PROJECT_NAME} ZLIB::ZLIB)
setup_geode_mod(${PROJECT_NAME})
