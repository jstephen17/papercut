#pragma once

#include <papercut/renderer/Texture.hpp>
#include <papercut/renderer/Shader.hpp>

#include <glad/glad.h>
#include <string>

class Renderer {
public:
    ~Renderer();

    bool init();
    bool loadImage(const std::string& filepath);
    void render();
    void terminate();

private:
    GLuint VAO = 0;
    GLuint VBO = 0;

    Shader shader;
    Texture texture;
};