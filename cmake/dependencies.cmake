
include(FetchContent)

# Build options for third-party dependencies
set(SPDLOG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_BENCH OFF CACHE BOOL "" FORCE)

# CMake-managed dependencies
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.15.3
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(
    spdlog
)

# System dependencies
find_package(PkgConfig REQUIRED)

# FreeType
find_package(Freetype REQUIRED)

# Chafa
pkg_check_modules(CHAFA REQUIRED IMPORTED_TARGET
    chafa
)

# FFmpeg
pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET
    libavformat
    libavcodec
    libavutil
    libswscale
)

# Wayland
pkg_check_modules(WAYLAND REQUIRED IMPORTED_TARGET
    wayland-client
    wayland-egl
)

# EGL
pkg_check_modules(EGL REQUIRED IMPORTED_TARGET
    egl
)

# Wayland protocol generator
find_program(WAYLAND_SCANNER
    NAMES wayland-scanner
    REQUIRED
)

message(STATUS "All project dependencies discovered.")
