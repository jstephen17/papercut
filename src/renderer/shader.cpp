
#include <papercut/renderer/Shader.hpp>

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

    std::string readFile(const std::string& filepath) {
        std::ifstream file(filepath);

        if (!file.is_open()) {
            std::cerr << "Failed to open shader file: "
                      << filepath << '\n';
            return {};
        }

        std::stringstream buffer;
        buffer << file.rdbuf();

        return buffer.str();
    }

    GLuint compileShader(GLenum type, const std::string& source) {
        GLuint shaderID = glCreateShader(type);

        if (shaderID == 0) {
            std::cerr << "Failed to create shader object.\n";
            return 0;
        }

        const char* sourceCode = source.c_str();

        glShaderSource(shaderID, 1, &sourceCode, nullptr);
        glCompileShader(shaderID);

        GLint success = GL_FALSE;
        glGetShaderiv(shaderID, GL_COMPILE_STATUS, &success);

        if (!success) {
            GLint logLength = 0;
            glGetShaderiv(shaderID, GL_INFO_LOG_LENGTH, &logLength);

            std::vector<char> log(logLength > 0 ? logLength : 1);

            glGetShaderInfoLog(
                shaderID,
                static_cast<GLsizei>(log.size()),
                nullptr,
                log.data()
            );

            std::cerr << "Shader compilation failed:\n"
                      << log.data() << '\n';

            glDeleteShader(shaderID);
            return 0;
        }

        return shaderID;
    }

}

Shader::~Shader() {
    terminate();
}

bool Shader::loadFromFiles(
    const std::string& vertexPath,
    const std::string& fragmentPath
) {
    std::string vertexSource = readFile(vertexPath);
    std::string fragmentSource = readFile(fragmentPath);

    if (vertexSource.empty() || fragmentSource.empty()) {
        std::cerr << "Failed to load shader source files.\n";
        return false;
    }

    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource);

    if (vertexShader == 0) {
        return false;
    }

    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    if (fragmentShader == 0) {
        glDeleteShader(vertexShader);
        return false;
    }

    GLuint newProgram = glCreateProgram();

    if (newProgram == 0) {
        std::cerr << "Failed to create shader program.\n";
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return false;
    }

    glAttachShader(newProgram, vertexShader);
    glAttachShader(newProgram, fragmentShader);

    glLinkProgram(newProgram);

    GLint success = GL_FALSE;
    glGetProgramiv(newProgram, GL_LINK_STATUS, &success);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    if (!success) {
        GLint logLength = 0;
        glGetProgramiv(newProgram, GL_INFO_LOG_LENGTH, &logLength);

        std::vector<char> log(logLength > 0 ? logLength : 1);

        glGetProgramInfoLog(
            newProgram,
            static_cast<GLsizei>(log.size()),
            nullptr,
            log.data()
        );

        std::cerr << "Shader program linking failed:\n"
                  << log.data() << '\n';

        glDeleteProgram(newProgram);
        return false;
    }

    // Replace the previous program only after successful linking.
    terminate();
    programID = newProgram;

    return true;
}

void Shader::use() const {
    if (isLoaded()) {
        glUseProgram(programID);
    }
}

void Shader::terminate() {
    if (isLoaded()) {
        glDeleteProgram(programID);
        programID = 0;
    }
}

GLuint Shader::getID() const {
    return programID;
}

bool Shader::isLoaded() const {
    return programID != 0;
}
