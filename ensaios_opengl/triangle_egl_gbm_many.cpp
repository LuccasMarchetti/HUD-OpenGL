#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <chrono>
#include <vector>
#include <random>

#include <gbm.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>

#ifndef EGL_PLATFORM_GBM_KHR
#define EGL_PLATFORM_GBM_KHR 0x31D7
#endif

constexpr int WIDTH = 1600;
constexpr int HEIGHT = 1200;
constexpr int NUM_FRAMES = 100;
constexpr int NUM_TRIANGLES = 1000;

const char* vertex_shader_src =
    "attribute vec4 pos;\n"
    "attribute vec4 color;\n"
    "varying vec4 v_color;\n"
    "void main() {\n"
    "  gl_Position = pos;\n"
    "  v_color = color;\n"
    "}\n";

const char* fragment_shader_src =
    "precision mediump float;\n"
    "varying vec4 v_color;\n"
    "void main() {\n"
    "  gl_FragColor = v_color;\n"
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
    glBindAttribLocation(program, 1, "color");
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
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            const unsigned char* pixel = data + (y * width + x) * 4;
            fwrite(pixel, 1, 3, f); // Só RGB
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

    // Buffers para todos os triângulos
    std::vector<GLfloat> vertices(NUM_TRIANGLES * 3 * 4); // 3 vértices, 4 coords cada
    std::vector<GLfloat> colors(NUM_TRIANGLES * 3 * 4);   // 3 vértices, 4 cores cada

    std::mt19937 rng(42);
    std::uniform_real_distribution<float> pos_dist(-1.0f, 1.0f);
    std::uniform_real_distribution<float> color_dist(0.0f, 1.0f);

    using namespace std::chrono;
    double total_ms = 0.0, min_ms = 1e9, max_ms = 0.0;

    for (int frame = 0; frame < NUM_FRAMES; ++frame) {
        // Gera triângulos aleatórios para cada quadro (animação)
        for (int t = 0; t < NUM_TRIANGLES; ++t) {
            float cx = pos_dist(rng) * 0.8f;
            float cy = pos_dist(rng) * 0.8f;
            float size = 0.05f + 0.05f * color_dist(rng);
            for (int v = 0; v < 3; ++v) {
                float angle = 2.0f * 3.1415926f * (v / 3.0f) + frame * 0.01f;
                vertices[(t*3+v)*4+0] = cx + size * cos(angle);
                vertices[(t*3+v)*4+1] = cy + size * sin(angle);
                vertices[(t*3+v)*4+2] = 0.0f;
                vertices[(t*3+v)*4+3] = 1.0f;
                // Cor aleatória
                colors[(t*3+v)*4+0] = color_dist(rng);
                colors[(t*3+v)*4+1] = color_dist(rng);
                colors[(t*3+v)*4+2] = color_dist(rng);
                colors[(t*3+v)*4+3] = 1.0f;
            }
        }

        auto t0 = high_resolution_clock::now();

        glViewport(0, 0, WIDTH, HEIGHT);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, vertices.data());
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, colors.data());
        glEnableVertexAttribArray(1);

        glDrawArrays(GL_TRIANGLES, 0, NUM_TRIANGLES * 3);

        glFinish();

        unsigned char* pixels = new unsigned char[WIDTH * HEIGHT * 4];
        glReadPixels(0, 0, WIDTH, HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

        // Salva a imagem do quadro -- Remover para testes de performance
        // char filename[128];
        // snprintf(filename, sizeof(filename), "frame_%04d.ppm", frame);
        // save_ppm(filename, WIDTH, HEIGHT, pixels);
        delete[] pixels;
        //

        auto t1 = high_resolution_clock::now();
        double ms = duration<double, std::milli>(t1 - t0).count();
        total_ms += ms;
        if (ms < min_ms) min_ms = ms;
        if (ms > max_ms) max_ms = ms;
    }

    double avg_ms = total_ms / NUM_FRAMES;
    double fps = 1000.0 / avg_ms;

    printf("Frames renderizados: %d\n", NUM_FRAMES);
    printf("Triângulos por quadro: %d\n", NUM_TRIANGLES);
    printf("Latência média por quadro: %.3f ms\n", avg_ms);
    printf("Latência mínima: %.3f ms\n", min_ms);
    printf("Latência máxima: %.3f ms\n", max_ms);
    printf("FPS estimado: %.2f\n", fps);

    eglDestroySurface(egl_display, egl_surface);
    eglDestroyContext(egl_display, egl_context);
    eglTerminate(egl_display);
    gbm_device_destroy(gbm);
    close(drm_fd);

    return 0;
}