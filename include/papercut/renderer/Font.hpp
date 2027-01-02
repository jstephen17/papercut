#pragma once

#include <glad/glad.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#include <string>
#include <unordered_map>

struct Glyph {
    GLuint textureID = 0;

    int width = 0;
    int height = 0;

    int bearingX = 0;
    int bearingY = 0;

    unsigned int advance = 0;
};

class Font {
public:
    Font() = default;
    ~Font();

    Font(const Font&) = delete;
    Font& operator=(const Font&) = delete;

    bool loadFromFile(
        const std::string& filepath,
        unsigned int fontSize
    );

    void terminate();

    const Glyph* getGlyph(char character) const;
    float getLineHeight() const;
    float getAscender() const;

    bool isLoaded() const;

    static bool measureCharacterAspectRatio(
        const std::string& filepath,
        unsigned int fontSize,
        float& aspectRatio
    );

private:
    FT_Library library = nullptr;
    FT_Face face = nullptr;

    std::unordered_map<char, Glyph> glyphs;

    float lineHeight = 0.0f;
    float ascender = 0.0f;

    bool loaded = false;
};
