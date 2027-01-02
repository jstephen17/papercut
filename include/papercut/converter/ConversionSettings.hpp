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

    CharacterSet characterSet = CharacterSet::Basic;
    std::string customCharacters;

    // Image adjustments
    float brightness = 0.0f;           // -1.0 to 1.0
    float contrast = 1.0f;             // 0.1 to 3.0

    // Optional binary threshold
    bool thresholdEnabled = false;
    float brightnessThreshold = 0.25f;  // 0.0 to 1.0

    // Chafa preprocessing
    bool preprocessingEnabled = false;
    bool invertBrightness = false;
    bool colorEnabled = false;

    std::string fontpath = "";
    unsigned int fontsize = 18;
};