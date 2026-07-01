cmake_minimum_required(VERSION 3.16)
project(lynx-gcs CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Paths into the lynx tree (this CMake lives in gcs/).
set(LYNX_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)

# whisker: header-only, from the project submodule. Consumed as a subdirectory,
# so it builds nothing of its own (no raylib/GoogleTest fetches) and just hands
# us the whisker::whisker interface target.
add_subdirectory(${LYNX_ROOT}/third_party/whisker ${CMAKE_BINARY_DIR}/whisker)

# raylib: the desktop window + graphics backend.
include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git
  GIT_TAG 5.5)
FetchContent_MakeAvailable(raylib)

# nlohmann/json: header-only JSON for settings persistence.
FetchContent_Declare(json
  URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz)
FetchContent_MakeAvailable(json)

add_executable(lynx-gcs
  main.cpp
  config/config.cpp
  themes/themes.cpp
  ${LYNX_ROOT}/src/proto/radio_proto.c) # shared wire structs + CRC with the FC

# gcs/ so headers can #include "app.hpp" / "ui/ui.hpp" from any subdirectory;
# src/ so we can pull in proto/radio_proto.h directly (shared with the firmware).
target_include_directories(lynx-gcs PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${LYNX_ROOT}/src)
target_link_libraries(lynx-gcs PRIVATE whisker::whisker raylib nlohmann_json::nlohmann_json)
