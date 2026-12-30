#pragma once

#include <glad/glad.h>
#include <string>

class Shader {
    public:
        Shader() = default;
        ~Shader();

        Shader(const Shader&) = delete;
        Shader& operator=(const Shader&) = delete;

        bool loadFromFiles(
            const std::string& vertexPath,
            const std::string& fragmentPath
        );

        void use() const;
        void terminate();

        GLuint getID() const;
        bool isLoaded() const;

    private:
        GLuint programID = 0;


};