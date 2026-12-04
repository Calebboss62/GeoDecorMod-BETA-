
cmake_minimum_required(VERSION 3.20)
project(GeoDecorCoreTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(geodecor-core-tests
    test_main.cpp
    ../src/core/LevelString.cpp
    ../src/core/ThemeAnalyzer.cpp
    ../src/core/BlockDNA.cpp
    ../src/core/DecorationPlanner.cpp
    ../src/core/DecorationEngine.cpp
)

target_include_directories(geodecor-core-tests PRIVATE ../src/core)

if (MSVC)
    target_compile_options(geodecor-core-tests PRIVATE /W4 /WX)
else()
    target_compile_options(geodecor-core-tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

enable_testing()
add_test(NAME geodecor-core-tests COMMAND geodecor-core-tests)

add_executable(geodecor-placement-tests
    placement_transaction_tests.cpp
    ../src/core/PlacementTransaction.cpp
)
target_include_directories(geodecor-placement-tests PRIVATE ../src/core)
if (MSVC)
    target_compile_options(geodecor-placement-tests PRIVATE /W4 /WX)
else()
    target_compile_options(geodecor-placement-tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME geodecor-placement-tests COMMAND geodecor-placement-tests)

add_executable(geodecor-template-tests
    template_tests.cpp
    ../src/core/DecorationTemplate.cpp
)
target_include_directories(geodecor-template-tests PRIVATE ../src/core)
if (MSVC)
    target_compile_options(geodecor-template-tests PRIVATE /W4 /WX)
else()
    target_compile_options(geodecor-template-tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME geodecor-template-tests COMMAND geodecor-template-tests)

add_executable(geodecor-plist-tests
    plist_level_string_tests.cpp
    ../src/integration/PlistLevelString.cpp
)
target_include_directories(geodecor-plist-tests PRIVATE ../src/integration)
if (MSVC)
    target_compile_options(geodecor-plist-tests PRIVATE /W4 /WX)
else()
    target_compile_options(geodecor-plist-tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_test(NAME geodecor-plist-tests COMMAND geodecor-plist-tests)
