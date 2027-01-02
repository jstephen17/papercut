
#include <papercut/converter/ASCIIConverter.hpp>

#include <chafa.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

std::string getCharacterRamp(const ConversionSettings& settings) {
    // Ordered from least ink to most ink.
    static const std::string basic =
        " .:-=+*#%@";

    static const std::string extended =
        R"( .'`^",:;Il!i~+_-?][}{1)(|\/tfjrxnuvczXYUJCLQ0OZmwqpdbkhao*#MW&8%B@$)";

    std::string ramp;

    switch (settings.characterSet) {
        case CharacterSet::Basic:
            ramp = basic;
            break;

        case CharacterSet::Extended:
            ramp = extended;
            break;

        case CharacterSet::Custom:
            ramp = settings.customCharacters;
            break;
    }

    // Keep only printable ASCII characters and remove duplicates.
    std::string filtered;

    for (unsigned char character : ramp) {
        if (character < 32 || character > 126)
            continue;

        if (filtered.find(static_cast<char>(character)) == std::string::npos)
            filtered += static_cast<char>(character);
    }

    return filtered;
}

unsigned char adjustChannel(
    unsigned char value,
    float brightness,
    float contrast
) {
    float normalized = static_cast<float>(value) / 255.0f;

    normalized =
        (normalized - 0.5f) * contrast
        + 0.5f
        + brightness;

    normalized = std::clamp(normalized, 0.0f, 1.0f);

    return static_cast<unsigned char>(
        std::round(normalized * 255.0f)
    );
}

RGBColor adjustColor(
    const RGBColor& color,
    float brightness,
    float contrast
) {
    return {
        adjustChannel(color.r, brightness, contrast),
        adjustChannel(color.g, brightness, contrast),
        adjustChannel(color.b, brightness, contrast)
    };
}

float calculateLuminance(
    unsigned char red,
    unsigned char green,
    unsigned char blue
) {
    return (
        0.2126f * red +
        0.7152f * green +
        0.0722f * blue
    ) / 255.0f;
}


bool preparePixels(
    const ImageData& image,
    const ConversionSettings& settings,
    std::vector<unsigned char>& output
) {
    output = image.pixels;

    for (std::size_t i = 0; i < output.size(); i += 4) {
        unsigned char& red = output[i];
        unsigned char& green = output[i + 1];
        unsigned char& blue = output[i + 2];

        red = adjustChannel(red, settings.brightness, settings.contrast);
        green = adjustChannel(green, settings.brightness, settings.contrast);
        blue = adjustChannel(blue, settings.brightness, settings.contrast);
    }

    return true;
}


float calculateCellBrightness(
    const std::vector<unsigned char>& pixels,
    int imageWidth,
    int imageHeight,
    int columns,
    int rows,
    int cellX,
    int cellY
) {
    int x0 = cellX * imageWidth / columns;
    int x1 = (cellX + 1) * imageWidth / columns;

    int y0 = cellY * imageHeight / rows;
    int y1 = (cellY + 1) * imageHeight / rows;

    x0 = std::clamp(x0, 0, imageWidth - 1);
    y0 = std::clamp(y0, 0, imageHeight - 1);

    x1 = std::clamp(std::max(x1, x0 + 1), 1, imageWidth);
    y1 = std::clamp(std::max(y1, y0 + 1), 1, imageHeight);

    double totalBrightness = 0.0;
    std::size_t pixelCount = 0;

    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            const std::size_t index =
                (static_cast<std::size_t>(y) * imageWidth + x) * 4;

            const float luminance = calculateLuminance(
                pixels[index],
                pixels[index + 1],
                pixels[index + 2]
            );

            const float alpha =
                static_cast<float>(pixels[index + 3]) / 255.0f;

            // Transparent pixels contribute as black.
            totalBrightness += luminance * alpha;
            ++pixelCount;
        }
    }

    if (pixelCount == 0)
        return 0.5f;

    return static_cast<float>(totalBrightness / pixelCount);
}

float srgbToLinear(float value) {
    value /= 255.0f;

    if (value <= 0.04045f) {
        return value / 12.92f;
    }

    return std::pow(
        (value + 0.055f) / 1.055f,
        2.4f
    );
}

std::uint8_t linearToSrgb(double value) {
    value = std::clamp(value, 0.0, 1.0);

    double srgb;

    if (value <= 0.0031308) {
        srgb = value * 12.92;
    } else {
        srgb = 1.055 * std::pow(value, 1.0 / 2.4) - 0.055;
    }

    return static_cast<std::uint8_t>(
        std::round(srgb * 255.0)
    );
}

RGBColor calculateCellColor(
    const std::vector<unsigned char>& pixels,
    int imageWidth,
    int imageHeight,
    int columns,
    int rows,
    int cellX,
    int cellY
) {
    int x0 = cellX * imageWidth / columns;
    int x1 = (cellX + 1) * imageWidth / columns;

    int y0 = cellY * imageHeight / rows;
    int y1 = (cellY + 1) * imageHeight / rows;

    x0 = std::clamp(x0, 0, imageWidth - 1);
    y0 = std::clamp(y0, 0, imageHeight - 1);

    x1 = std::clamp(std::max(x1, x0 + 1), 1, imageWidth);
    y1 = std::clamp(std::max(y1, y0 + 1), 1, imageHeight);

    double totalRed = 0.0;
    double totalGreen = 0.0;
    double totalBlue = 0.0;
    double totalAlpha = 0.0;

    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            const std::size_t index =
                (static_cast<std::size_t>(y) * imageWidth + x) * 4;

            const double alpha =
                static_cast<double>(pixels[index + 3]) / 255.0;

            totalRed += srgbToLinear(pixels[index]) * alpha;
            totalGreen += srgbToLinear(pixels[index + 1]) * alpha;
            totalBlue += srgbToLinear(pixels[index + 2]) * alpha;

            totalAlpha += alpha;
        }
    }

    if (totalAlpha <= 0.0) {
        return {0, 0, 0};
    }

    return {
        linearToSrgb(totalRed / totalAlpha),
        linearToSrgb(totalGreen / totalAlpha),
        linearToSrgb(totalBlue / totalAlpha)
    };
}

char selectCharacter(
    float brightness,
    const std::string& ramp,
    bool darkToDense=false
) {
    brightness = std::clamp(brightness, 0.0f, 1.0f);

    // Dark pixels use sparse characters.
    // Bright pixels use dense characters.
    float density = brightness;

    if(darkToDense){
        density = 1.0f - brightness;
    }

    const std::size_t index = static_cast<std::size_t>(
        std::round(density * (ramp.size() - 1))
    );

    return ramp[index];
}

} // namespace

bool ASCIIConverter::convert(
    const ImageData& image,
    const ConversionSettings& settings
) {
    clear();

    if (!image.isValid()) {
        std::cerr << "Invalid image data.\n";
        return false;
    }

    if (
        settings.columns <= 0 ||
        !std::isfinite(settings.characterAspectRatio) ||
        settings.characterAspectRatio <= 0.0f
    ) {
        std::cerr << "Invalid conversion settings.\n";
        return false;
    }

    if (
        !std::isfinite(settings.brightness) ||
        settings.brightness < -1.0f ||
        settings.brightness > 1.0f
    ) {
        std::cerr << "Brightness must be between -1.0 and 1.0.\n";
        return false;
    }

    if (
        !std::isfinite(settings.contrast) ||
        settings.contrast < 0.1f ||
        settings.contrast > 3.0f
    ) {
        std::cerr << "Contrast must be between 0.1 and 3.0.\n";
        return false;
    }

    if (
        !std::isfinite(settings.brightnessThreshold) ||
        settings.brightnessThreshold < 0.0f ||
        settings.brightnessThreshold > 1.0f
    ) {
        std::cerr << "Brightness threshold must be between 0 and 1.\n";
        return false;
    }

    const std::string ramp = getCharacterRamp(settings);

    if (ramp.size() < 2) {
        std::cerr << "Character set must contain at least two unique printable ASCII characters.\n";
        return false;
    }

    const float imageAspect =
        static_cast<float>(image.width) / image.height;

    columns = settings.columns;

    rows = std::max(
        1,
        static_cast<int>(
            std::round(columns * settings.characterAspectRatio / imageAspect)
        )
    );

    // Apply brightness, contrast and optional threshold.
    std::vector<unsigned char> processedPixels;

    if (!preparePixels(image, settings, processedPixels)) {
        clear();
        return false;
    }

    // Initialize Chafa.
    using SymbolMapPtr = std::unique_ptr<
        ChafaSymbolMap,
        decltype(&chafa_symbol_map_unref)
    >;

    SymbolMapPtr symbolMap(
        chafa_symbol_map_new(),
        chafa_symbol_map_unref
    );

    if (!symbolMap) {
        std::cerr << "Failed to create Chafa symbol map.\n";
        clear();
        return false;
    }

    chafa_symbol_map_add_by_tags(
        symbolMap.get(),
        CHAFA_SYMBOL_TAG_ASCII
    );

    using ConfigPtr = std::unique_ptr<
        ChafaCanvasConfig,
        decltype(&chafa_canvas_config_unref)
    >;

    ConfigPtr config(
        chafa_canvas_config_new(),
        chafa_canvas_config_unref
    );

    if (!config) {
        std::cerr << "Failed to create Chafa canvas config.\n";
        clear();
        return false;
    }

    chafa_canvas_config_set_geometry(
        config.get(),
        columns,
        rows
    );

    chafa_canvas_config_set_pixel_mode(
        config.get(),
        CHAFA_PIXEL_MODE_SYMBOLS
    );

    chafa_canvas_config_set_canvas_mode(
        config.get(),
        CHAFA_CANVAS_MODE_TRUECOLOR
    );

    chafa_canvas_config_set_symbol_map(
        config.get(),
        symbolMap.get()
    );

    chafa_canvas_config_set_preprocessing_enabled(
        config.get(),
        settings.preprocessingEnabled
    );

    using CanvasPtr = std::unique_ptr<
        ChafaCanvas,
        decltype(&chafa_canvas_unref)
    >;

    CanvasPtr canvas(
        chafa_canvas_new(config.get()),
        chafa_canvas_unref
    );

    if (!canvas) {
        std::cerr << "Failed to create Chafa canvas.\n";
        clear();
        return false;
    }

    chafa_canvas_draw_all_pixels(
        canvas.get(),
        CHAFA_PIXEL_RGBA8_UNASSOCIATED,
        processedPixels.data(),
        image.width,
        image.height,
        image.width * 4
    );

    // Generate brightness-based ASCII output and matching color data.
    lines.reserve(rows);
    colors.reserve(rows);

    for (int y = 0; y < rows; ++y) {
        std::string line;
        line.reserve(columns);

        std::vector<RGBColor> colorLine;
        colorLine.reserve(columns);

        for (int x = 0; x < columns; ++x) {
            const float brightness = calculateCellBrightness(
                processedPixels,
                image.width,
                image.height,
                columns,
                rows,
                x,
                y
            );

            const RGBColor sampledColor = calculateCellColor(
                image.pixels,
                image.width,
                image.height,
                columns,
                rows,
                x,
                y
            );

            const RGBColor color = adjustColor(
                sampledColor,
                settings.brightness,
                settings.contrast
            );

            
            char character;

            if (
                settings.thresholdEnabled &&
                (
                    settings.darkToDense
                        ? brightness >= settings.brightnessThreshold
                        : brightness <= settings.brightnessThreshold
                )
            ) {
                character = settings.darkToDense
                    ? ramp.back()
                    : ramp.front();
            } else {
                character = selectCharacter(
                    brightness,
                    ramp,
                    settings.darkToDense
                );
            }

            line += character;


            colorLine.push_back(color);
        }

        lines.push_back(std::move(line));
        colors.push_back(std::move(colorLine));
    }

    return true;
}

bool ASCIIConverter::saveToFile(
    const std::string& filepath
) const {
    if (lines.empty()) {
        std::cerr << "No ASCII data to save.\n";
        return false;
    }

    std::ofstream file(
        filepath,
        std::ios::out | std::ios::binary
    );

    if (!file.is_open()) {
        std::cerr << "Failed to open output file: "
                  << filepath << '\n';
        return false;
    }

    for (const auto& line : lines)
        file << line << '\n';

    if (!file.good()) {
        std::cerr << "Failed while writing ASCII output.\n";
        return false;
    }

    return true;
}

const std::vector<std::string>& ASCIIConverter::getLines() const {
    return lines;
}

const std::vector<std::vector<RGBColor>>& ASCIIConverter::getColors() const {
    return colors;
}

int ASCIIConverter::getColumns() const {
    return columns;
}

int ASCIIConverter::getRows() const {
    return rows;
}

void ASCIIConverter::clear() {
    lines.clear();
    colors.clear();

    columns = 0;
    rows = 0;
}