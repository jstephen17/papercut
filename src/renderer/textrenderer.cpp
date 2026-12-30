
#include <papercut/renderer/TextRenderer.hpp>

#include <iostream>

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

    // Reserve space for six vertices.
    // Each vertex contains x, y, u, v.
    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(float) * 6 * 4,
        nullptr,
        GL_DYNAMIC_DRAW
    );

    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        4 * sizeof(float),
        nullptr
    );

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1,
        2,
        GL_FLOAT,
        GL_FALSE,
        4 * sizeof(float),
        reinterpret_cast<void*>(2 * sizeof(float))
    );

    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    shader.use();

    GLint textureLocation = glGetUniformLocation(
        shader.getID(),
        "uTexture"
    );

    glUniform1i(textureLocation, 0);

    initialized = true;
    return true;
}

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

    if (screenWidth <= 0.0f || screenHeight <= 0.0f || scale <= 0.0f) {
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
        red,
        green,
        blue
    );

    glActiveTexture(GL_TEXTURE0);

    glBindVertexArray(VAO);

    // Glyph textures contain coverage in their red channel.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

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

        if (glyph->textureID != 0 && width > 0.0f && height > 0.0f) {

            // Two triangles forming one glyph quad.
            // Top-left UV starts at (0, 0) because FreeType's
            // bitmap rows are uploaded in top-to-bottom order.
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

        // Advance cursor to the next glyph.
        cursorX += glyph->advance * scale;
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
