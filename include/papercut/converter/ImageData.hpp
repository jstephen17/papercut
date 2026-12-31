
#pragma once

#include <string>
#include <vector>

struct ImageData {
    int width = 0;
    int height = 0;
    int channels = 0;

    // Pixel data stored as RGBA.
    std::vector<unsigned char> pixels;

    bool loadFromFile(const std::string& filepath);
    bool isValid() const;
    void clear();
};
