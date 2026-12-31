
#include <papercut/converter/ImageData.hpp>

#include <stb_image.h>

#include <iostream>
#include <utility>

bool ImageData::loadFromFile(const std::string& filepath) {

    clear();

    int loadedWidth = 0;
    int loadedHeight = 0;
    int originalChannels = 0;

    unsigned char* image = stbi_load(
        filepath.c_str(),
        &loadedWidth,
        &loadedHeight,
        &originalChannels,
        STBI_rgb_alpha
    );

    if (!image) {
        std::cerr << "Failed to load image: "
                  << filepath << "\n"
                  << "Reason: " << stbi_failure_reason() << "\n";
        return false;
    }

    if (loadedWidth <= 0 || loadedHeight <= 0) {
        stbi_image_free(image);
        return false;
    }

    width = loadedWidth;
    height = loadedHeight;
    channels = 4;

    const size_t pixelCount =
        static_cast<size_t>(width) *
        static_cast<size_t>(height) * 4;

    pixels.assign(image, image + pixelCount);

    stbi_image_free(image);

    return isValid();
}

bool ImageData::isValid() const {

    if (width <= 0 || height <= 0 || channels != 4) {
        return false;
    }

    const size_t expectedSize =
        static_cast<size_t>(width) *
        static_cast<size_t>(height) * 4;

    return pixels.size() == expectedSize;
}

void ImageData::clear() {

    width = 0;
    height = 0;
    channels = 0;

    pixels.clear();
}
