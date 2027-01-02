#pragma once

#include <string>

enum class CharacterSet {
    Basic,
    Extended,
    Custom
};

struct ConversionSettings {
    int columns = 180;
    float characterAspectRatio = 0.5f;

    CharacterSet characterSet = CharacterSet::Extended;
    std::string customCharacters;

    // Image adjustments
    float brightness = 0.0f;           // -1.0 to 1.0
    float contrast = 1.0f;             // 0.1 to 3.0

    // Optional binary threshold
    bool thresholdEnabled = false;
    float brightnessThreshold = 0.0f;  // 0.0 to 1.0

    // Chafa preprocessing
    bool preprocessingEnabled = false;
    bool darkToDense = false;           // Dark pixels use denser characters.
    bool colorEnabled = true;

    std::string fontpath = "";
    unsigned int fontsize = 18;
};