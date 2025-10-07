#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

#include <gbm.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>

#ifndef EGL_PLATFORM_GBM_KHR
#define EGL_PLATFORM_GBM_KHR 0x31D7
#endif

// Tamanho da janela offscreen
constexpr int WIDTH = 640;
constexpr int HEIGHT = 480;

// Vertex shader GLSL (OpenGL ES 2.0)
const char* vertex_shader_src =
    "attribute vec4 pos;\n"
    "void main() {\n"
    "  gl_Position = pos;\n"
    "}\n";

// Fragment shader GLSL
const char* fragment_shader_src =
    "precision mediump float;\n"
    "void main() {\n"
    "  gl_FragColor = vec4(1.0, 0.3, 0.0, 1.0);\n"
    "}\n";

static GLuint compile_shader(GLenum type, const char* src) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    GLint compiled;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        char buffer[512];
        glGetShaderInfoLog(shader, 512, nullptr, buffer);
        fprintf(stderr, "Shader compile error: %s\n", buffer);
        exit(1);
    }
    return shader;
}

static GLuint create_program() {
    GLuint vertex_shader = compile_shader(GL_VERTEX_SHADER, vertex_shader_src);
    GLuint fragment_shader = compile_shader(GL_FRAGMENT_SHADER, fragment_shader_src);

    GLuint program = glCreateProgram();
    glAttachShader(program, vertex_shader);
    glAttachShader(program, fragment_shader);
    glBindAttribLocation(program, 0, "pos");
    glLinkProgram(program);

    GLint linked;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        char buffer[512];
        glGetProgramInfoLog(program, 512, nullptr, buffer);
        fprintf(stderr, "Program link error: %s\n", buffer);
        exit(1);
    }
    return program;
}

static void save_ppm(const char* filename, int width, int height, const unsigned char* data) {
    FILE* f = fopen(filename, "wb");
    fprintf(f, "P6\n%d %d\n255\n", width, height);
    // O framebuffer vem invertido verticalmente, então invertemos na hora de salvar
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            const unsigned char* pixel = data + (y * width + x) * 4;
            fwrite(pixel, 1, 3, f); // Escreve só R, G, B
        }
    }
    fclose(f);
}

int main() {
    int drm_fd = open("/dev/dri/renderD128", O_RDWR | O_CLOEXEC);
    if (drm_fd < 0) {
        perror("Failed to open /dev/dri/renderD128");
        return 1;
    }

    gbm_device* gbm = gbm_create_device(drm_fd);
    if (!gbm) {
        fprintf(stderr, "Failed to create gbm device\n");
        return 1;
    }

    EGLDisplay egl_display = eglGetPlatformDisplay(EGL_PLATFORM_GBM_KHR, gbm, nullptr);
    if (egl_display == EGL_NO_DISPLAY) {
        fprintf(stderr, "Failed to get EGL display\n");
        return 1;
    }

    if (!eglInitialize(egl_display, nullptr, nullptr)) {
        fprintf(stderr, "Failed to initialize EGL\n");
        return 1;
    }

    static const EGLint config_attribs[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
        EGL_NONE
    };

    EGLConfig egl_config;
    EGLint num_configs;
    if (!eglChooseConfig(egl_display, config_attribs, &egl_config, 1, &num_configs) || num_configs == 0) {
        fprintf(stderr, "Failed to choose EGL config\n");
        return 1;
    }

    static const EGLint pbuffer_attribs[] = {
        EGL_WIDTH, WIDTH,
        EGL_HEIGHT, HEIGHT,
        EGL_NONE,
    };

    EGLSurface egl_surface = eglCreatePbufferSurface(egl_display, egl_config, pbuffer_attribs);
    if (egl_surface == EGL_NO_SURFACE) {
        fprintf(stderr, "Failed to create EGL Pbuffer surface\n");
        return 1;
    }

    static const EGLint context_attribs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 2,
        EGL_NONE
    };

    EGLContext egl_context = eglCreateContext(egl_display, egl_config, EGL_NO_CONTEXT, context_attribs);
    if (egl_context == EGL_NO_CONTEXT) {
        fprintf(stderr, "Failed to create EGL context\n");
        return 1;
    }

    if (!eglMakeCurrent(egl_display, egl_surface, egl_surface, egl_context)) {
        fprintf(stderr, "Failed to make EGL context current\n");
        return 1;
    }

    GLuint program = create_program();
    glUseProgram(program);

    GLfloat vertices[] = {
         0.0f,  0.5f, 0.0f, 1.0f,  // topo
        -0.5f, -0.5f, 0.0f, 1.0f,  // esquerda
         0.5f, -0.5f, 0.0f, 1.0f   // direita
    };

    GLuint pos_attrib = 0; // porque bindAttribLocation já fixou em 0
    glVertexAttribPointer(pos_attrib, 4, GL_FLOAT, GL_FALSE, 0, vertices);
    glEnableVertexAttribArray(pos_attrib);

    glViewport(0, 0, WIDTH, HEIGHT);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glDrawArrays(GL_TRIANGLES, 0, 3);

    glFinish();

    unsigned char pixels[WIDTH * HEIGHT * 4];
    glReadPixels(0, 0, WIDTH, HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    save_ppm("output.ppm", WIDTH, HEIGHT, pixels);

    printf("Rendered triangle saved as output.ppm\n");

    eglDestroySurface(egl_display, egl_surface);
    eglDestroyContext(egl_display, egl_context);
    eglTerminate(egl_display);
    gbm_device_destroy(gbm);
    close(drm_fd);

    return 0;
}
