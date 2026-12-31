#include <papercut/renderer/Renderer.hpp>

#include <iostream>

Renderer::~Renderer() {
    terminate();
}

bool Renderer::init() {
    if (VAO != 0 || VBO != 0) {
        std::cerr << "Renderer is already initialized.\n";
        return false;
    }

    if (!shader.loadFromFiles(
        "assets/shaders/image.vert",
        "assets/shaders/image.frag"
    )) {
        std::cerr << "Failed to initialize renderer shaders.\n";
        return false;
    }

    // Two triangles forming a fullscreen quad.
    // Each vertex: position (x, y), texture coordinates (u, v).
    constexpr float vertices[] = {
        // Position       // Texture coordinates
        -1.0f, -1.0f,      0.0f, 0.0f,
         1.0f, -1.0f,      1.0f, 0.0f,
         1.0f,  1.0f,      1.0f, 1.0f,

        -1.0f, -1.0f,      0.0f, 0.0f,
         1.0f,  1.0f,      1.0f, 1.0f,
        -1.0f,  1.0f,      0.0f, 1.0f
    };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_STATIC_DRAW
    );

    // Attribute 0: vertex position (2 floats).
    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        4 * sizeof(float),
        nullptr
    );
    glEnableVertexAttribArray(0);

    // Attribute 1: texture coordinates (2 floats).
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

    // The image shader samples from texture unit 0.
    shader.use();

    GLint textureLocation = glGetUniformLocation(
        shader.getID(),
        "uTexture"
    );

    if (textureLocation == -1) {
        std::cerr << "Failed to find uTexture shader uniform.\n";
        terminate();
        return false;
    }

    glUniform1i(textureLocation, 0);

    return true;
}

bool Renderer::loadImage(const std::string& filepath) {
    if (VAO == 0 || VBO == 0) {
        std::cerr << "Cannot load image: renderer is not initialized.\n";
        return false;
    }

    return texture.loadFromFile(filepath);
}

void Renderer::render() {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (VAO == 0 || !shader.isLoaded() || !texture.isLoaded()) {
        return;
    }

    shader.use();
    texture.bind(GL_TEXTURE0);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    glBindVertexArray(0);
    texture.unbind();
}

void Renderer::terminate() {
    texture.terminate();
    shader.terminate();

    if (VBO != 0) {
        glDeleteBuffers(1, &VBO);
        VBO = 0;
    }

    if (VAO != 0) {
        glDeleteVertexArrays(1, &VAO);
        VAO = 0;
    }
}
