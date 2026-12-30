#include <papercut/renderer/Texture.hpp>

#include <stb_image.h>
#include <iostream>

Texture::~Texture(){
    terminate();
}

bool Texture::loadFromFile(const std::string& filepath){

    if(filepath.empty()){
        std::cerr << "Cannot load image from file, filepath is an empty string.\n";
        return false;
    }

    int newWidth, newHeight, newChannels;

    stbi_set_flip_vertically_on_load(true);
    unsigned char* imageData = stbi_load(filepath.c_str(), &newWidth, &newHeight, &newChannels, 4);

    if(!imageData){
        std::cerr << "Cannot load image from file, stbi_load failed to load '" << filepath << "'.\n";
        return false;
    }

    if(isLoaded()){
        glDeleteTextures(1, &textureID);
        textureID = 0;
    }

    width = newWidth;
    height = newHeight;
    channels = newChannels;

    glGenTextures(1, &textureID);

    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA8,
        width,
        height,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        imageData
    );

    stbi_image_free(imageData);
    
    return true;
}

void Texture::bind (GLenum textureUnit) const {
    glActiveTexture(textureUnit);
    glBindTexture(GL_TEXTURE_2D, textureID);
}

void Texture::unbind() const {
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::terminate(){
    if(isLoaded()){
        glDeleteTextures(1, &textureID);
        textureID = 0;
    }

    width = 0;
    height = 0;
    channels = 0;
}

int Texture::getWidth() const { return width; }
int Texture::getHeight() const { return height; }
GLuint Texture::getID() const { return textureID; }
bool Texture::isLoaded() const { return textureID != 0; }