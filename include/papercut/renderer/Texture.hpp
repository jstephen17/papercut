#pragma once

#include <glad/glad.h>
#include <string>

class Texture{
    public:
        Texture() = default;
        ~Texture();

        bool loadFromFile(const std::string& filepath);
        void bind (GLenum textureUnit = GL_TEXTURE0) const;
        void unbind() const;
        void terminate();


        int getWidth() const;
        int getHeight() const;
        GLuint getID() const;
        bool isLoaded() const;


    private:
        GLuint textureID = 0;

        int width = 0;
        int height = 0;
        int channels = 0;

};