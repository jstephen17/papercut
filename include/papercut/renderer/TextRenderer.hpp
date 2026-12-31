
#pragma once

#include <papercut/renderer/Font.hpp>
#include <papercut/renderer/Shader.hpp>
#include <papercut/converter/ASCIICharacter.hpp>

#include <glad/glad.h>

#include <string>
#include <vector>

enum class TextWrapMode {
    None,
    Word,
    Character
};

enum class TextAlignment {
    Left,
    Center,
    Right
};

struct TextLayout {
    float scale = 1.0f;

    float maxWidth = 0.0f;
    float lineSpacing = 1.0f;

    TextWrapMode wrapMode = TextWrapMode::None;
    TextAlignment alignment = TextAlignment::Left;
};

class TextRenderer {
public:
    TextRenderer() = default;
    ~TextRenderer();

    TextRenderer(const TextRenderer&) = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;

    bool init();

    void drawText(
        const Font& font,
        const std::string& text,
        float x,
        float baselineY,
        float screenWidth,
        float screenHeight,
        float scale = 1.0f,
        float red = 1.0f,
        float green = 1.0f,
        float blue = 1.0f
    );

    float measureTextWidth(
        const Font& font,
        const std::string& text,
        float scale = 1.0f
    ) const;

    void drawTextBlock(
        const Font& font,
        const std::string& text,
        float x,
        float y,
        float screenWidth,
        float screenHeight,
        const TextLayout& layout,
        float red = 1.0f,
        float green = 1.0f,
        float blue = 1.0f
    );

    void drawTextCentered(
        const Font& font,
        const std::string& text,
        float screenWidth,
        float screenHeight,
        const TextLayout& layout = {},
        float red = 1.0f,
        float green = 1.0f,
        float blue = 1.0f
    );

    void drawColoredTextBlock(
        const Font& font,
        const std::vector<std::string>& lines,
        const std::vector<std::vector<RGBColor>>& colors,
        float x,
        float y,
        float screenWidth,
        float screenHeight,
        const TextLayout& layout
    );

    void terminate();

    bool isInitialized() const;

private:
    std::vector<std::string> layoutLines(
        const Font& font,
        const std::string& text,
        float maxWidth,
        float scale,
        TextWrapMode wrapMode
    ) const;

    GLuint VAO = 0;
    GLuint VBO = 0;

    Shader shader;

    bool initialized = false;
};
