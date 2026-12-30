#pragma once

#include <papercut/renderer/Font.hpp>
#include <papercut/renderer/Shader.hpp>

#include <glad/glad.h>
#include <string>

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

    void terminate();

    bool isInitialized() const;

private:
    GLuint VAO = 0;
    GLuint VBO = 0;

    Shader shader;

    bool initialized = false;
};

