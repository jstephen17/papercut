#pragma once

#include <cstdint>
#include <string>

#include <wayland-client.h>


struct Output {
    uint32_t registryName = 0;
    uint32_t version = 0;

    wl_output* proxy = nullptr;

    std::string name;
    std::string description;

    std::string make;
    std::string model;

    int32_t x = 0;
    int32_t y = 0;

    int32_t physicalWidth = 0;
    int32_t physicalHeight = 0;

    int32_t width = 0;
    int32_t height = 0;

    int32_t refreshRate = 0;
    int32_t scale = 1;
    int32_t transform = 0;

    bool hasCurrentMode = false;
    bool initialStateComplete = false;
};