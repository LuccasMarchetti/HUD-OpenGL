#ifndef GLUTILS_HPP
#define GLUTILS_HPP

#include <stdexcept>
#include <iostream>
#include <cstring>

inline void checkOpenGLError(const char* msg) {
    GLenum err;
    while ((err = glGetError()) != GL_NO_ERROR) {
        std::cerr << "[OpenGL ERROR] " << msg << ": " << std::hex << err << std::dec << std::endl;
        throw std::runtime_error(msg);
    }
}

inline GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint compiled;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        char buffer[512];
        glGetShaderInfoLog(shader, sizeof(buffer), nullptr, buffer);
        throw std::runtime_error(std::string("Shader compilation failed: ") + buffer);
    } else {
        char buffer[512];
        glGetShaderInfoLog(shader, 512, nullptr, buffer);
        if (strlen(buffer) > 0) {
            std::cerr << "Aviso no shader: " << buffer << std::endl;
        }
    }
    return shader;

    GLint success;
}

#endif // GLUTILS_HPP