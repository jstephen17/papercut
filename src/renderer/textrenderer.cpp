
#include <papercut/renderer/TextRenderer.hpp>

#include <algorithm>
#include <iostream>
#include <sstream>

TextRenderer::~TextRenderer() {
    terminate();
}

bool TextRenderer::init() {

    if (initialized) {
        return false;
    }

    if (!shader.loadFromFiles(
        "assets/shaders/text.vert",
        "assets/shaders/text.frag"
    )) {
        std::cerr << "Failed to load text shaders.\n";
        return false;
    }

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(float) * 6 * 4,
        nullptr,
        GL_DYNAMIC_DRAW
    );

    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float), nullptr
    );
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float),
        reinterpret_cast<void*>(2 * sizeof(float))
    );
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    shader.use();

    GLint textureLocation =
        glGetUniformLocation(shader.getID(), "uTexture");

    glUniform1i(textureLocation, 0);

    initialized = true;
    return true;
}

float TextRenderer::measureTextWidth(
    const Font& font,
    const std::string& text,
    float scale
) const {

    if (!font.isLoaded() || scale <= 0.0f) {
        return 0.0f;
    }

    float currentWidth = 0.0f;
    float maximumWidth = 0.0f;

    for (char character : text) {

        if (character == '\n') {
            maximumWidth = std::max(maximumWidth, currentWidth);
            currentWidth = 0.0f;
            continue;
        }

        const Glyph* glyph = font.getGlyph(character);

        if (!glyph) {
            continue;
        }

        currentWidth += glyph->advance * scale;
    }

    return std::max(maximumWidth, currentWidth);
}

// Text layout and wrapping
std::vector<std::string> TextRenderer::layoutLines(
    const Font& font,
    const std::string& text,
    float maxWidth,
    float scale,
    TextWrapMode wrapMode
) const {

    std::vector<std::string> lines;

    if (text.empty()) {
        return lines;
    }

    // Split explicit newlines first.
    std::stringstream input(text);
    std::string sourceLine;

    while (std::getline(input, sourceLine)) {

        if (wrapMode == TextWrapMode::None ||
            maxWidth <= 0.0f) {

            lines.push_back(sourceLine);
            continue;
        }

        std::string currentLine;

        for (char character : sourceLine) {

            std::string candidate = currentLine + character;

            if (measureTextWidth(font, candidate, scale) <= maxWidth ||
                currentLine.empty()) {

                currentLine = candidate;
                continue;
            }

            if (wrapMode == TextWrapMode::Character) {

                lines.push_back(currentLine);
                currentLine = std::string(1, character);
                continue;
            }

            // Word wrapping: prefer the last whitespace boundary.
            size_t breakPosition = currentLine.find_last_of(" \t");

            if (breakPosition == std::string::npos) {

                // No whitespace available; fall back to character wrapping.
                lines.push_back(currentLine);
                currentLine = std::string(1, character);
            }
            else {

                std::string nextLine =
                    currentLine.substr(breakPosition + 1);

                currentLine =
                    currentLine.substr(0, breakPosition);

                if (!currentLine.empty()) {
                    lines.push_back(currentLine);
                }

                // Don't carry leading whitespace onto the next line.
                while (!nextLine.empty() &&
                       (nextLine.front() == ' ' ||
                        nextLine.front() == '\t')) {
                    nextLine.erase(nextLine.begin());
                }

                currentLine = nextLine + character;
            }
        }

        lines.push_back(currentLine);
    }

    // Preserve a trailing explicit newline as an empty line.
    if (!text.empty() && text.back() == '\n') {
        lines.emplace_back();
    }

    return lines;
}


// Single-line renderer
void TextRenderer::drawText(
    const Font& font,
    const std::string& text,
    float x,
    float baselineY,
    float screenWidth,
    float screenHeight,
    float scale,
    float red,
    float green,
    float blue
) {

    if (!initialized || !font.isLoaded()) {
        return;
    }

    if (screenWidth <= 0.0f ||
        screenHeight <= 0.0f ||
        scale <= 0.0f) {
        return;
    }

    shader.use();

    glUniform2f(
        glGetUniformLocation(shader.getID(), "uScreenSize"),
        screenWidth,
        screenHeight
    );

    glUniform3f(
        glGetUniformLocation(shader.getID(), "uTextColor"),
        red, green, blue
    );

    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(VAO);

    glEnable(GL_BLEND);
    //glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    float cursorX = x;

    for (char character : text) {

        const Glyph* glyph = font.getGlyph(character);

        if (!glyph) {
            continue;
        }

        float xpos = cursorX + glyph->bearingX * scale;
        float ypos = baselineY - glyph->bearingY * scale;

        float width = glyph->width * scale;
        float height = glyph->height * scale;

        if (glyph->textureID != 0 &&
            width > 0.0f &&
            height > 0.0f) {

            float vertices[6][4] = {
                { xpos,         ypos + height, 0.0f, 1.0f },
                { xpos,         ypos,          0.0f, 0.0f },
                { xpos + width, ypos,          1.0f, 0.0f },

                { xpos,         ypos + height, 0.0f, 1.0f },
                { xpos + width, ypos,          1.0f, 0.0f },
                { xpos + width, ypos + height, 1.0f, 1.0f }
            };

            glBindTexture(GL_TEXTURE_2D, glyph->textureID);
            glBindBuffer(GL_ARRAY_BUFFER, VBO);

            glBufferSubData(
                GL_ARRAY_BUFFER,
                0,
                sizeof(vertices),
                vertices
            );

            glDrawArrays(GL_TRIANGLES, 0, 6);
        }

        cursorX += glyph->advance * scale;
    }

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glDisable(GL_BLEND);
}


// Multiline text renderer
void TextRenderer::drawTextBlock(
    const Font& font,
    const std::string& text,
    float x,
    float y,
    float screenWidth,
    float screenHeight,
    const TextLayout& layout,
    float red,
    float green,
    float blue
) {

    if (!initialized || !font.isLoaded()) {
        return;
    }

    if (layout.scale <= 0.0f ||
        layout.lineSpacing <= 0.0f ||
        screenWidth <= 0.0f ||
        screenHeight <= 0.0f) {
        return;
    }

    std::vector<std::string> lines = layoutLines(
        font,
        text,
        layout.maxWidth,
        layout.scale,
        layout.wrapMode
    );

    if (lines.empty()) {
        return;
    }

    float lineHeight =
        font.getLineHeight() * layout.scale * layout.lineSpacing;

    float ascender =
        font.getAscender() * layout.scale;

    float blockWidth = 0.0f;

    for (const auto& line : lines) {
        blockWidth = std::max(
            blockWidth,
            measureTextWidth(font, line, layout.scale)
        );
    }

    // Alignment area: maxWidth when wrapping is enabled,
    // otherwise the width of the longest actual line.
    float alignmentWidth =
        layout.maxWidth > 0.0f ? layout.maxWidth : blockWidth;

    for (size_t i = 0; i < lines.size(); ++i) {

        float lineWidth =
            measureTextWidth(font, lines[i], layout.scale);

        float lineX = x;

        switch (layout.alignment) {

            case TextAlignment::Center:
                lineX += (alignmentWidth - lineWidth) * 0.5f;
                break;

            case TextAlignment::Right:
                lineX += alignmentWidth - lineWidth;
                break;

            case TextAlignment::Left:
            default:
                break;
        }

        float baselineY = y + ascender + i * lineHeight;

        drawText(
            font,
            lines[i],
            lineX,
            baselineY,
            screenWidth,
            screenHeight,
            layout.scale,
            red,
            green,
            blue
        );
    }
}


// Centered text block
void TextRenderer::drawTextCentered(
    const Font& font,
    const std::string& text,
    float screenWidth,
    float screenHeight,
    const TextLayout& layout,
    float red,
    float green,
    float blue
) {

    if (!font.isLoaded() ||
        screenWidth <= 0.0f ||
        screenHeight <= 0.0f ||
        layout.scale <= 0.0f ||
        layout.lineSpacing <= 0.0f) {
        return;
    }

    std::vector<std::string> lines = layoutLines(
        font,
        text,
        layout.maxWidth,
        layout.scale,
        layout.wrapMode
    );

    if (lines.empty()) {
        return;
    }

    float blockWidth = 0.0f;

    for (const auto& line : lines) {
        blockWidth = std::max(
            blockWidth,
            measureTextWidth(font, line, layout.scale)
        );
    }

    float lineHeight =
        font.getLineHeight() * layout.scale * layout.lineSpacing;

    float blockHeight = lines.size() * lineHeight;

    float x = (screenWidth - blockWidth) * 0.5f;
    float y = (screenHeight - blockHeight) * 0.5f;

    TextLayout centeredLayout = layout;
    centeredLayout.alignment = TextAlignment::Center;

    // Align against the actual text block width, not the full screen.
    centeredLayout.maxWidth = blockWidth;

    drawTextBlock(
        font,
        text,
        x,
        y,
        screenWidth,
        screenHeight,
        centeredLayout,
        red,
        green,
        blue
    );
}

void TextRenderer::drawColoredTextBlock(
    const Font& font,
    const std::vector<std::string>& lines,
    const std::vector<std::vector<RGBColor>>& colors,
    float x,
    float y,
    float screenWidth,
    float screenHeight,
    const TextLayout& layout
) {
    if (!initialized || !font.isLoaded()) {
        return;
    }

    if (lines.empty() ||
        lines.size() != colors.size() ||
        layout.scale <= 0.0f ||
        layout.lineSpacing <= 0.0f ||
        screenWidth <= 0.0f ||
        screenHeight <= 0.0f) {
        return;
    }

    shader.use();

    glUniform2f(
        glGetUniformLocation(shader.getID(), "uScreenSize"),
        screenWidth,
        screenHeight
    );

    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(VAO);

    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    const float lineHeight =
        font.getLineHeight() * layout.scale * layout.lineSpacing;

    const float ascender =
        font.getAscender() * layout.scale;

    for (std::size_t row = 0; row < lines.size(); ++row) {
        const std::string& line = lines[row];
        const auto& colorLine = colors[row];

        if (colorLine.size() != line.size()) {
            glBindVertexArray(0);
            glDisable(GL_BLEND);

            std::cerr << "Character and color grid dimensions do not match.\n";
            return;
        }

        const float lineWidth =
            measureTextWidth(font, line, layout.scale);

        float lineX = x;

        const float alignmentWidth =
            layout.maxWidth > 0.0f ? layout.maxWidth : lineWidth;

        switch (layout.alignment) {
            case TextAlignment::Center:
                lineX += (alignmentWidth - lineWidth) * 0.5f;
                break;

            case TextAlignment::Right:
                lineX += alignmentWidth - lineWidth;
                break;

            case TextAlignment::Left:
            default:
                break;
        }

        const float baselineY = y + ascender + row * lineHeight;

        float cursorX = lineX;

        for (std::size_t column = 0; column < line.size(); ++column) {
            const char character = line[column];
            const RGBColor& color = colorLine[column];

            const Glyph* glyph = font.getGlyph(character);

            if (!glyph) {
                continue;
            }

            const float xpos =
                cursorX + glyph->bearingX * layout.scale;

            const float ypos =
                baselineY - glyph->bearingY * layout.scale;

            const float width = glyph->width * layout.scale;
            const float height = glyph->height * layout.scale;

            if (glyph->textureID != 0 &&
                width > 0.0f &&
                height > 0.0f) {

                glUniform3f(
                    glGetUniformLocation(shader.getID(), "uTextColor"),
                    color.r / 255.0f,
                    color.g / 255.0f,
                    color.b / 255.0f
                );

                float vertices[6][4] = {
                    { xpos,         ypos + height, 0.0f, 1.0f },
                    { xpos,         ypos,          0.0f, 0.0f },
                    { xpos + width, ypos,          1.0f, 0.0f },

                    { xpos,         ypos + height, 0.0f, 1.0f },
                    { xpos + width, ypos,          1.0f, 0.0f },
                    { xpos + width, ypos + height, 1.0f, 1.0f }
                };

                glBindTexture(GL_TEXTURE_2D, glyph->textureID);
                glBindBuffer(GL_ARRAY_BUFFER, VBO);

                glBufferSubData(
                    GL_ARRAY_BUFFER,
                    0,
                    sizeof(vertices),
                    vertices
                );

                glDrawArrays(GL_TRIANGLES, 0, 6);
            }

            cursorX += glyph->advance * layout.scale;
        }
    }

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glDisable(GL_BLEND);
}

void TextRenderer::terminate() {

    if (VBO != 0) {
        glDeleteBuffers(1, &VBO);
        VBO = 0;
    }

    if (VAO != 0) {
        glDeleteVertexArrays(1, &VAO);
        VAO = 0;
    }

    shader.terminate();

    initialized = false;
}

bool TextRenderer::isInitialized() const {
    return initialized;
}
