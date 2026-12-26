
cmake_minimum_required(VERSION 3.24)

project(papercut
    VERSION 0.1.0
    DESCRIPTION "A lightweight wayland ASCII live wallpaper engine"
    LANGUAGES C CXX
)

# Language configuration
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Project options
option(ASCII_WALLPAPER_BUILD_TESTS
    "Build project tests"
    OFF
)

# Dependencies
include(cmake/dependencies.cmake)
include(cmake/waylandprotocols.cmake)

# Vendored libraries

# GLAD
set(GLAD_DIR "${CMAKE_CURRENT_SOURCE_DIR}/extern/glad")

if(NOT EXISTS "${GLAD_DIR}/src/glad.c")
    message(FATAL_ERROR "GLAD source not found.")
endif()

if(NOT EXISTS "${GLAD_DIR}/include/glad/glad.h")
    message(FATAL_ERROR "GLAD header not found.")
endif()

add_library(glad STATIC
    "${GLAD_DIR}/src/glad.c"
)

target_include_directories(glad PUBLIC
    "${GLAD_DIR}/include"
)

# stb_image
add_library(stb_image INTERFACE)

target_include_directories(stb_image INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/stb"
)

#nlohmann_json
add_library(nlohmann_json INTERFACE)

target_include_directories(nlohmann_json INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/extern"
)

add_library(nlohmann_json::nlohmann_json ALIAS nlohmann_json)

# Application executable
file(GLOB_RECURSE PROJECT_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_executable(papercut
    ${PROJECT_SOURCES}
)

# Wayland protocol generation
set(LAYER_SHELL_XML
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/wlr-protocols/unstable/wlr-layer-shell-unstable-v1.xml"
)

add_wayland_protocol(
    papercut
    "${LAYER_SHELL_XML}"
)

# Locate standard Wayland protocol definitions
pkg_get_variable(WAYLAND_PROTOCOLS_DIR wayland-protocols pkgdatadir)

set(XDG_SHELL_XML
    "${WAYLAND_PROTOCOLS_DIR}/stable/xdg-shell/xdg-shell.xml"
)

add_wayland_protocol(
    papercut
    "${XDG_SHELL_XML}"
)

# Include directories
target_include_directories(papercut PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

# Link dependencies
target_link_libraries(papercut PRIVATE

    # CMake dependencies
    spdlog::spdlog
    Freetype::Freetype

    # System dependencies
    PkgConfig::CHAFA
    PkgConfig::FFMPEG
    PkgConfig::WAYLAND
    PkgConfig::EGL

    # Vendored dependencies
    glad
    stb_image
    nlohmann_json::nlohmann_json
)

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")

    target_compile_options(papercut PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:-Wall>
        $<$<COMPILE_LANGUAGE:CXX>:-Wextra>
        $<$<COMPILE_LANGUAGE:CXX>:-Wpedantic>
    )

endif()

# Build information
message(STATUS "------------------------------------")
message(STATUS "ASCII Wallpaper Engine")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "------------------------------------")
