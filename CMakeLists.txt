cmake_minimum_required(VERSION 3.25)
project(AdventOfCode2025 CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Thin static archives: the .a references the object files instead of copying them, which saves a
# second copy of every object (libsolutions.a is 100+ MB in debug-info builds). GNU ar only, and
# the archive breaks if the object files are moved or deleted.
if(NOT APPLE)
    set(CMAKE_CXX_ARCHIVE_CREATE "<CMAKE_AR> qcT <TARGET> <LINK_FLAGS> <OBJECTS>")
    set(CMAKE_CXX_ARCHIVE_APPEND "<CMAKE_AR> qT <TARGET> <LINK_FLAGS> <OBJECTS>")
endif()

# Fetch dependencies as release tarballs (pinned by hash) rather than git clones: no .git history
# in every build directory (json's alone is ~330 MB). To upgrade one, change the URL and update
# URL_HASH (sha256sum of the downloaded archive).
include(FetchContent)

# Fetch Catch2 for testing
FetchContent_Declare(
  Catch2
  URL            https://github.com/catchorg/Catch2/archive/refs/tags/v3.12.0.tar.gz
  URL_HASH       SHA256=e077079f214afc99fee940d91c14cf1a8c1d378212226bb9f50efff75fe07b23
)

# Fetch nlohmann/json for JSON parsing
FetchContent_Declare(
  json
  URL            https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
  URL_HASH       SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
)

# Fetch scnlib for input parsing
FetchContent_Declare(
  scn
  URL            https://github.com/eliaskosunen/scnlib/archive/refs/tags/v4.0.1.tar.gz
  URL_HASH       SHA256=ece17b26840894cc57a7127138fe4540929adcb297524dec02c490c233ff46a7
  SYSTEM
)

# Fetch CTRE for compile-time regular expressions
FetchContent_Declare(
  ctre
  URL            https://github.com/hanickadot/compile-time-regular-expressions/archive/refs/tags/v3.9.0.tar.gz
  URL_HASH       SHA256=55778712968d4f3ad00e9d20fc4d2149d14d96b4ff3dab086613797cd2ccd2b2
  SYSTEM
)

FetchContent_MakeAvailable(Catch2 json scn ctre)

# Add Catch2's CMake modules to the path
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)

# Set default build type if not specified
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# Configure flags for each build type
# Debug is -O1 so ranges code gets inlined; for full step-through of one file, use
# AOC_OPTIMIZE_OFF (util.hh) there, which leaves headers (std/ranges) optimized.
set(CMAKE_CXX_FLAGS_DEBUG "-g -O1")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
# RelWithDebInfo is the sanitizer sweep build (build-asan); keep asserts enabled.
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O2 -g")
# Profile (build-prof): release optimization plus symbols and frame pointers for perf.
set(CMAKE_CXX_FLAGS_PROFILE "-O3 -g -fno-omit-frame-pointer -DNDEBUG")
set(CMAKE_C_FLAGS_PROFILE "-O3 -g -fno-omit-frame-pointer -DNDEBUG")

# UBSan + libstdc++ assertions in Debug and RelWithDebInfo; ASan (the expensive one)
# only in RelWithDebInfo.
option(AOC_SANITIZE "Enable sanitizers in Debug and RelWithDebInfo builds" ON)
if(AOC_SANITIZE)
    set(AOC_SAN_CONFIGS "$<CONFIG:Debug,RelWithDebInfo>")
    set(AOC_ASAN_CONFIGS "$<CONFIG:RelWithDebInfo>")
    add_compile_options($<${AOC_SAN_CONFIGS}:-fsanitize=undefined>
                        $<${AOC_SAN_CONFIGS}:-fno-sanitize-recover=undefined>
                        $<${AOC_SAN_CONFIGS}:-fno-omit-frame-pointer>
                        $<${AOC_SAN_CONFIGS}:-D_GLIBCXX_ASSERTIONS>
                        $<${AOC_ASAN_CONFIGS}:-fsanitize=address>
                        # GCC's ASan instrumentation produces -Wmaybe-uninitialized false
                        # positives inside libstdc++ (std::function/std::regex); keep the
                        # warning visible but don't let -Werror fail the build on it.
                        $<$<AND:$<CXX_COMPILER_ID:GNU>,${AOC_ASAN_CONFIGS}>:-Wno-error=maybe-uninitialized>)
    add_link_options($<${AOC_SAN_CONFIGS}:-fsanitize=undefined>
                     $<${AOC_SAN_CONFIGS}:-fno-sanitize-recover=undefined>
                     $<${AOC_ASAN_CONFIGS}:-fsanitize=address>)
endif()

# Generate compile_commands.json for language server
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Optional: Run clang-tidy during build (uncomment to enable)
# find_program(CLANG_TIDY_EXE NAMES "clang-tidy")
# if(CLANG_TIDY_EXE)
#     set(CMAKE_CXX_CLANG_TIDY "${CLANG_TIDY_EXE}")
# endif()

# Find OpenSSL (install via: brew install openssl)
find_package(OpenSSL QUIET)
if(NOT OpenSSL_FOUND)
    message(FATAL_ERROR
        "OpenSSL not found. Please install it:\n"
        "  macOS:  brew install openssl\n"
        "  Ubuntu: sudo apt install libssl-dev\n"
        "  Fedora: sudo dnf install openssl-devel"
    )
endif()

# Add include directory
include_directories(include)

# Find all day*.cc files across all years
file(GLOB_RECURSE DAY_SOURCES "src/*/day*.cc")

# Static library containing all solutions (avoids compiling day*.cc twice)
add_library(solutions STATIC ${DAY_SOURCES})
target_link_libraries(solutions PUBLIC OpenSSL::Crypto nlohmann_json::nlohmann_json scn::scn ctre::ctre)
if(MSVC)
    target_compile_options(solutions PRIVATE /W4 /WX)
else()
    target_compile_options(solutions PRIVATE -Wall -Wextra -Wpedantic
        $<$<NOT:$<CONFIG:Debug>>:-Werror>)
endif()

# Main executable that runs solutions
add_executable(aoc src/main.cc)
target_link_libraries(aoc PRIVATE solutions)

# Verify executable for checking solutions against expected answers
add_executable(verify src/verify.cc src/dispatch.cc)
target_link_libraries(verify PRIVATE solutions nlohmann_json::nlohmann_json)

# Enable testing
enable_testing()

# Find all test files in tests directory
file(GLOB TEST_SOURCES "tests/test_*.cc")

# Create test executable for each test file
foreach(TEST_SOURCE ${TEST_SOURCES})
    get_filename_component(TEST_NAME ${TEST_SOURCE} NAME_WE)

    add_executable(${TEST_NAME} ${TEST_SOURCE})
    target_link_libraries(${TEST_NAME} PRIVATE Catch2::Catch2WithMain)
    target_compile_definitions(${TEST_NAME} PRIVATE TESTING)

    # Enable warnings for tests too
    if(MSVC)
        target_compile_options(${TEST_NAME} PRIVATE /W4)
    else()
        target_compile_options(${TEST_NAME} PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    # Register with CTest
    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
endforeach()

# Register verify as a CTest test (runs from project root for answers.json access)
add_test(NAME verify_solutions COMMAND verify)
set_tests_properties(verify_solutions PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
