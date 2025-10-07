// This file contains the implementation of the HudRenderer class, responsible for rendering the HUD (Heads-Up Display) using shaders.
// #define STB_TRUETYPE_IMPLEMENTATION
#include "HudRenderer.hpp"
#include "GLUtils.hpp"
#include <stdexcept>
#include <vector>
#include <deque>

#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <EGL/eglext.h>
#include <gbm.h>
#include <fcntl.h>
#include <unistd.h>
#include <chrono>
#include <mutex>

#include <drm_fourcc.h>


#include <stdio.h>
#include <stdlib.h>
#include <math.h>


#include "shaders/hud_fragment.h"
#include "shaders/hud_vertex.h"
#include "shaders/tex_fragment.h"
#include "shaders/tex_vertex.h"

#include "shaders/yaw_fragment.h"
#include "shaders/yaw_vertex.h"

#include "shaders/pitch_fragment.h"
#include "shaders/pitch_vertex.h"

#include "shaders/compositor_fragment.h"
#include "shaders/compositor_vertex.h"

#include "shaders/generic_fragment.h"
#include "shaders/generic_vertex.h"






static PFNEGLCREATEIMAGEKHRPROC eglCreateImageKHR = nullptr;
static PFNEGLDESTROYIMAGEKHRPROC eglDestroyImageKHR = nullptr;
static PFNGLEGLIMAGETARGETTEXTURE2DOESPROC glEGLImageTargetTexture2DOES = nullptr;


// Salva um frame do OpenGL em PPM
void save_frame_ppm(const char* filename, int width, int height) {
    std::vector<unsigned char> pixels_rgba(width * height * 4);
    std::vector<unsigned char> pixels_rgb(width * height * 3);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels_rgba.data());
    printf("Primeiros pixels: %02x %02x %02x %02x ...\n", pixels_rgba[0], pixels_rgba[1], pixels_rgba[2], pixels_rgba[3]);
    for (int i = 0; i < width * height; ++i) {
        pixels_rgb[i*3+0] = pixels_rgba[i*4+0];
        pixels_rgb[i*3+1] = pixels_rgba[i*4+1];
        pixels_rgb[i*3+2] = pixels_rgba[i*4+2];
    }
    FILE* f = fopen(filename, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", width, height);
    for (int y = height - 1; y >= 0; --y) {
        fwrite(&pixels_rgb[y * width * 3], 1, width * 3, f);
    }
    fclose(f);
}

HudRenderer::HudRenderer(int width, int height) : width(width), height(height) {
    sx = .5f / width;
    sy = .5f / height;
    // Initialize OpenGL context and shaders
    initOpenGL();

    yawProgram.width = width;
    yawProgram.height = height/10;
    yawProgram.vertex_shader = reinterpret_cast<const char*>(yaw_vertex);
    yawProgram.fragment_shader = reinterpret_cast<const char*>(yaw_fragment);

    pitchProgram.vertex_shader = reinterpret_cast<const char*>(pitch_vertex);
    pitchProgram.fragment_shader = reinterpret_cast<const char*>(pitch_fragment);

    compositorProgram.vertex_shader = reinterpret_cast<const char*>(compositor_vertex);
    compositorProgram.fragment_shader = reinterpret_cast<const char*>(compositor_fragment);

    genericProgram.vertex_shader = reinterpret_cast<const char*>(generic_vertex);
    genericProgram.fragment_shader = reinterpret_cast<const char*>(generic_fragment);

    // --- Shaders HUD ---
    hudProgram.vertex_shader = reinterpret_cast<const char*>(hud_vertex);
    hudProgram.fragment_shader = reinterpret_cast<const char*>(hud_fragment);

    // --- Shaders para texto ---
    textProgram.vertex_shader = reinterpret_cast<const char*>(tex_vertex);
    textProgram.fragment_shader = reinterpret_cast<const char*>(tex_fragment);

    if (!eglCreateImageKHR) eglCreateImageKHR = (PFNEGLCREATEIMAGEKHRPROC) eglGetProcAddress("eglCreateImageKHR");
    if (!eglDestroyImageKHR) eglDestroyImageKHR = (PFNEGLDESTROYIMAGEKHRPROC) eglGetProcAddress("eglDestroyImageKHR");
    if (!glEGLImageTargetTexture2DOES) glEGLImageTargetTexture2DOES = (PFNGLEGLIMAGETARGETTEXTURE2DOESPROC) eglGetProcAddress("glEGLImageTargetTexture2DOES");

    if (!eglCreateImageKHR) printf("eglGetProcAddress(\"eglCreateImageKHR\") failed\n");
    if (!eglDestroyImageKHR) printf("eglGetProcAddress(\"eglDestroyImageKHR\") failed\n");
    if (!glEGLImageTargetTexture2DOES) printf("eglGetProcAddress(\"glEGLImageTargetTexture2DOES\") failed\n");

    printf("Compositor");
    createProgramAndShaders(&compositorProgram, 0);
    printf("Yaw");
    createProgramAndShaders(&yawProgram, 0);
    printf("Pitch");
    createProgramAndShaders(&pitchProgram, 0);
    printf("Generic");
    createProgramAndShaders(&genericProgram, 0);

    createTextures();



    createProgramAndShaders(&hudProgram, 0);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, verts);
    glEnableVertexAttribArray(0);

    tempo_loc = glGetUniformLocation(hudProgram.program, "tempo");
    width_loc = glGetUniformLocation(hudProgram.program, "width");
    height_loc = glGetUniformLocation(hudProgram.program, "height");
    espessura_loc = glGetUniformLocation(hudProgram.program, "espessura");
    arco_loc = glGetUniformLocation(hudProgram.program, "arco");
    espaco_loc = glGetUniformLocation(hudProgram.program, "espaco");
    linha_espessura_loc = glGetUniformLocation(hudProgram.program, "linha_espessura");
    tam_linha_central_loc = glGetUniformLocation(hudProgram.program, "tam_linha_central");
    tam_linha_normal_loc = glGetUniformLocation(hudProgram.program, "tam_linha_normal");
    max_pitch_loc = glGetUniformLocation(hudProgram.program, "max_pitch");
    cor_arco_loc = glGetUniformLocation(hudProgram.program, "cor_arco");
    cor_linhas_loc = glGetUniformLocation(hudProgram.program, "cor_linhas");
    video_tex_loc = glGetUniformLocation(hudProgram.program, "video_tex");

    glUseProgram(hudProgram.program);
    glUniform1f(espaco_loc, espaco);
    glUniform1f(linha_espessura_loc, linha_espessura);
    glUniform1f(tam_linha_central_loc, tam_linha_central);
    glUniform1f(tam_linha_normal_loc, tam_linha_normal);
    glUniform1f(max_pitch_loc, max_pitch);
    glUniform3fv(cor_arco_loc, 1, cor_arco);
    glUniform3fv(cor_linhas_loc, 1, cor_linhas);

    float espessura = 0.002f;
    float arco = 120*3.1415926 / 180.0f;
    glUniform1f(espessura_loc, espessura);
    glUniform1f(arco_loc, arco);
    glUniform1f(width_loc, width);
    glUniform1f(height_loc, height);

    createTextures();


    createProgramAndShaders(&textProgram, 1);

    glGenTextures(1, &video_tex);
    if (video_tex == 0) {
        std::cerr << "Falha ao gerar textura de vídeo!" << std::endl;
    }
    glBindTexture(GL_TEXTURE_2D, video_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenTextures(1, &output_tex);
    glBindTexture(GL_TEXTURE_2D, output_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    loadFont();
    loadAtlas();

    glBindFramebuffer(GL_FRAMEBUFFER, 0); // Desvincula por enquanto

    if (!eglMakeCurrent(egl_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT)) {
        printf("2");
        fprintf(stderr, "eglMakeCurrent failed: 0x%04x\n", eglGetError());
    }

}

HudRenderer::~HudRenderer() {
    // Cleanup resources
    cleanup();
}

void HudRenderer::initOpenGL() {
    int drm_fd = open("/dev/dri/card0", O_RDWR | O_CLOEXEC);
    if (drm_fd < 0) {
        perror("open /dev/dri/card0 failed");
    }

    gbm = gbm_create_device(drm_fd);
    if (!gbm) {
        fprintf(stderr, "gbm_create_device failed\n");
    }

    PFNEGLGETPLATFORMDISPLAYEXTPROC eglGetPlatformDisplayEXT = 
        (PFNEGLGETPLATFORMDISPLAYEXTPROC) eglGetProcAddress("eglGetPlatformDisplayEXT");
    if (!eglGetPlatformDisplayEXT) {
        fprintf(stderr, "eglGetProcAddress(\"eglGetPlatformDisplayEXT\") failed\n");
    }

    egl_display = EGL_NO_DISPLAY;
    if (eglGetPlatformDisplayEXT) {
        egl_display = eglGetPlatformDisplayEXT(EGL_PLATFORM_GBM_KHR, gbm, NULL);
        if (egl_display == EGL_NO_DISPLAY) {
            fprintf(stderr, "eglGetPlatformDisplayEXT failed\n");
        }
    }

    if (egl_display != EGL_NO_DISPLAY) {
        if (!eglInitialize(egl_display, NULL, NULL)) {
            fprintf(stderr, "eglInitialize failed: 0x%04x\n", eglGetError());
        }
    }

    // Escolha config, crie contexto, crie surface (pode ser gbm_surface ou pbuffer)
    EGLint config_attribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_NONE
    };
    EGLConfig config;
    EGLint num_configs;
    if (!eglChooseConfig(egl_display, config_attribs, &config, 1, &num_configs) || num_configs < 1) {
        fprintf(stderr, "eglChooseConfig failed\n");
    }

    EGLint ctx_attribs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 2,
        EGL_NONE
    };
    egl_ctx = eglCreateContext(egl_display, config, EGL_NO_CONTEXT, ctx_attribs);
    if (egl_ctx == EGL_NO_CONTEXT) {
        fprintf(stderr, "eglCreateContext failed: 0x%04x\n", eglGetError());
    }

    gbm_surface* gbm_surf = gbm_surface_create(gbm, width, height, GBM_FORMAT_ARGB8888, GBM_BO_USE_RENDERING);
    egl_surf = eglCreateWindowSurface(egl_display, config, (EGLNativeWindowType)gbm_surf, NULL);

    if (egl_surf == EGL_NO_SURFACE) {
        fprintf(stderr, "eglCreateWindowSurface failed: 0x%04x\n", eglGetError());
    }

    if (!eglMakeCurrent(egl_display, egl_surf, egl_surf, egl_ctx)) {
        fprintf(stderr, "eglMakeCurrent failed: 0x%04x\n", eglGetError());
        exit(1);
    }

    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        printf("GL error after eglMakeCurrent: 0x%04x\n", err);
    }

    // eglSwapBuffers(egl_display, egl_surf);

    glGenTextures(1, &rendered_tex);
    glBindTexture(GL_TEXTURE_2D, rendered_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Crie o FBO e associe a textura de saída
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rendered_tex, 0);
    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    printf("Framebuffer status: 0x%04x\n", status);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        printf("Framebuffer incomplete: 0x%04x\n", status);
        exit(1);
    }

    // printf("EGL extensions: %s\n", eglQueryString(egl_display, EGL_EXTENSIONS));
    // printf("  DRM_FORMAT=0x%08x\n", DRM_FORMAT_RGBA8888);

}

void HudRenderer::createProgramAndShaders(GLProgram *program, bool flag) {
    // Load and compile shaders
    program->program = glCreateProgram();
    if (program->program == 0) {
        std::cerr << "Falha ao criar programa!" << std::endl;
    }

    glAttachShader(program->program, compileShader(GL_VERTEX_SHADER, program->vertex_shader));
    glAttachShader(program->program, compileShader(GL_FRAGMENT_SHADER, program->fragment_shader));

    glBindAttribLocation(program->program, 0, "pos");
    if (flag == 1) {
        glBindAttribLocation(program->program, 1, "tex");
    }

    glLinkProgram(program->program);

    GLint linked;
    glGetProgramiv(program->program, GL_LINK_STATUS, &linked);
    if (!linked) {
        char buffer[512];
        glGetProgramInfoLog(program->program, sizeof(buffer), nullptr, buffer);
        std::cerr << "Program linking failed: " << buffer << std::endl;
        throw std::runtime_error(std::string("Program linking failed: ") + buffer);
    }
}

int HudRenderer::loadFont(){
    // --- stb_truetype: carregar fonte e gerar atlas ---
    FILE* f = fopen("arial.ttf", "rb");
    if (!f) { printf("Fonte arial.ttf não encontrada!\n"); return 1; }
    fread(ttf_buffer, 1, 1<<20, f);
    fclose(f);
    int result = stbtt_BakeFontBitmap(ttf_buffer, 0, 64.0f, bitmap, 512, 512, 32, 96, cdata);
    if (result < 0) {
        std::cerr << "Falha ao gerar atlas de fonte: " << result << std::endl;
        return result;
    }
    return 0;
}

void HudRenderer::loadAtlas(){
    // Geração da textura do atlas de fonte
    glGenTextures(1, &font_tex);
    GLenum err = glGetError();
    if (font_tex == 0 || err != GL_NO_ERROR) {
        printf("Falha ao gerar textura de fonte! glGenTextures error: 0x%04x\n", err);
    }

    glBindTexture(GL_TEXTURE_2D, font_tex);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        printf("Falha ao fazer bind da textura de fonte! glBindTexture error: 0x%04x\n", err);
    }

    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, 512, 512, 0, GL_ALPHA, GL_UNSIGNED_BYTE, bitmap);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        printf("Falha ao criar imagem da textura de fonte! glTexImage2D error: 0x%04x\n", err);
    }

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        printf("Falha ao definir GL_TEXTURE_MIN_FILTER! glTexParameteri error: 0x%04x\n", err);
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    err = glGetError();
    if (err != GL_NO_ERROR) {
        printf("Falha ao desassociar textura de fonte! glBindTexture(0) error: 0x%04x\n", err);
    }
}

void HudRenderer::createYawIndicatorTexture() {

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, verts);
    glEnableVertexAttribArray(0);

    width_loc = glGetUniformLocation(yawProgram.program, "width");
    height_loc = glGetUniformLocation(yawProgram.program, "global_height");
    espessura_loc = glGetUniformLocation(yawProgram.program, "espessura");
    espaco_loc = glGetUniformLocation(yawProgram.program, "espaco");

    glGenTextures(1, &yawProgram.texture);
    glBindTexture(GL_TEXTURE_2D, yawProgram.texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, yawProgram.width, yawProgram.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, yawProgram.texture, 0);

    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        printf("HUD static FBO incomplete: 0x%04x\n", status);
    }


    glViewport(0, 0, yawProgram.width, yawProgram.height);
    glClearColor(0, 0, 0, 0); // Fundo transparente
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(yawProgram.program);
    // glUniform1f(espaco_loc, espaco);

    float espessura = 0.002f;
    glUniform1f(espessura_loc, espessura);
    glUniform1f(width_loc, yawProgram.width);
    glUniform1f(height_loc, height);


    // HUD usa só atributo 0 (posição)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, verts);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glDisableVertexAttribArray(0);

    // glEnableVertexAttribArray(0);
    // // Três retângulos: esquerda, centro, direita
    // float center_x = 0.0f;
    // float rect_width = 0.01f;
    // float rect_height_center = 0.7f;
    // float rect_height_small = 0.35f;
    // float spacing = 0.1f;
    // int num_rects_each_side = 7; // desenha de -0.7 até +0.7 (inclusive centro)

    // // Desenha o retângulo central
    // {
    //     float x0 = center_x - rect_width / 2.0f;
    //     float x1 = center_x + rect_width / 2.0f;
    //     float y0 = -rect_height_center / 2.0f;
    //     float y1 =  rect_height_center / 2.0f;
    //     float v[12] = {
    //         x0, y0,
    //         x1, y0,
    //         x1, y1,
    //         x0, y0,
    //         x1, y1,
    //         x0, y1
    //     };
    //     glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, v);
    //     glDrawArrays(GL_TRIANGLES, 0, 6);
    // }

    // // Desenha retângulos à esquerda e à direita do centro
    // for (int side = -1; side <= 1; side += 2) { // -1 para esquerda, +1 para direita
    //     for (int i = 1; i <= num_rects_each_side; ++i) {
    //         float x = side * i * spacing;
    //         float height = ((i % 3) == 0) ? rect_height_center : rect_height_small;
    //         float x0 = x - rect_width / 2.0f;
    //         float x1 = x + rect_width / 2.0f;
    //         float y0 = -height / 2.0f;
    //         float y1 =  height / 2.0f;
    //         float v[12] = {
    //             x0, y0,
    //             x1, y0,
    //             x1, y1,
    //             x0, y0,
    //             x1, y1,
    //             x0, y1
    //         };
    //         glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, v);
    //         glDrawArrays(GL_TRIANGLES, 0, 6);
    //     }
    // }
    // glDisableVertexAttribArray(0);


    auto glfinish_start = std::chrono::high_resolution_clock::now();
    glFinish();
    auto glfinish_end = std::chrono::high_resolution_clock::now();
    double glfinish_ms = std::chrono::duration<double, std::milli>(glfinish_end - glfinish_start).count();
    printf("glFinish (yaw) took %.3f ms\n", glfinish_ms);

    // save_frame_ppm("yaw_indicator.ppm", yawProgram.width, yawProgram.height);

    // Desvincula o framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, 0);



    
}

// void HudRenderer::createRollIndicatorTexture() {
//     glGenTextures(1, &roll_tex);
//     glBindTexture(GL_TEXTURE_2D, roll_tex);
//     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
//     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
//     glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
// }

void HudRenderer::createPitchLadderTexture() {

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, verts);
    glEnableVertexAttribArray(0);

    width_loc = glGetUniformLocation(pitchProgram.program, "width");
    height_loc = glGetUniformLocation(pitchProgram.program, "height");
    espaco_loc = glGetUniformLocation(pitchProgram.program, "espaco");
    linha_espessura_loc = glGetUniformLocation(pitchProgram.program, "linha_espessura");
    tam_linha_central_loc = glGetUniformLocation(pitchProgram.program, "tam_linha_central");
    tam_linha_normal_loc = glGetUniformLocation(pitchProgram.program, "tam_linha_normal");
    max_pitch_loc = glGetUniformLocation(pitchProgram.program, "max_pitch");
    cor_linhas_loc = glGetUniformLocation(pitchProgram.program, "cor_linhas");

    glGenTextures(1, &pitchProgram.texture);
    glBindTexture(GL_TEXTURE_2D, pitchProgram.texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pitchProgram.texture, 0);

    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        printf("HUD static FBO incomplete: 0x%04x\n", status);
    }


    glViewport(0, 0, width, height);
    glClearColor(0, 0, 0, 0); // Fundo transparente
    glClear(GL_COLOR_BUFFER_BIT);


    glUseProgram(pitchProgram.program);

    glUniform1f(espaco_loc, espaco);
    glUniform1f(linha_espessura_loc, linha_espessura);
    glUniform1f(tam_linha_central_loc, tam_linha_central);
    glUniform1f(tam_linha_normal_loc, tam_linha_normal);
    glUniform1f(max_pitch_loc, max_pitch);

    glUniform1f(width_loc, width);
    glUniform1f(height_loc, height);

    // HUD usa só atributo 0 (posição)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, verts);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glDisableVertexAttribArray(0);

    glFinish();

    // save_frame_ppm("pitch_indicator.ppm", width, height);

    // Desvincula o framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void HudRenderer::createTextures(){
    // Criação de texturas adicionais, se necessário
    
    createYawIndicatorTexture();
    createPitchLadderTexture();
    
    // createRollIndicatorTexture();
    GLuint composite_tex;
    glGenTextures(1, &composite_tex);
    glBindTexture(GL_TEXTURE_2D, composite_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);


    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, composite_tex, 0);
    glViewport(0, 0, width, height);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(compositorProgram.program);

    // Assume que o compositor usa sampler2D tex0 e tex1
    GLint tex0_loc = glGetUniformLocation(compositorProgram.program, "base_tex");

    GLint tex1_loc = glGetUniformLocation(compositorProgram.program, "overlay_tex");

    GLint ang_loc = glGetUniformLocation(compositorProgram.program, "angle");

    std::cout << "Valor de tex0: " << tex0_loc << std::endl;
    std::cout << "Valor de tex1: " << tex1_loc << std::endl;
    
    // generateText(0, tex0_loc, tex1_loc, ang_loc);
    // generateText(10, tex0_loc, tex1_loc, ang_loc);
    // generateText(20, tex0_loc, tex1_loc, ang_loc);
    // generateText(30, tex0_loc, tex1_loc, ang_loc);
    // generateText(40, tex0_loc, tex1_loc, ang_loc);
    // generateText(50, tex0_loc, tex1_loc, ang_loc);
    // generateText(60, tex0_loc, tex1_loc, ang_loc);
}

void HudRenderer::generateText(float ang, GLuint tex0_loc, GLuint tex1_loc, GLuint ang_loc) {
    static int frame_num = 0;
    glUseProgram(genericProgram.program);
    // glActiveTexture(GL_TEXTURE0);
    // glBindTexture(GL_TEXTURE_2D, pitchProgram.texture);

    // glUniform1i(tex0_loc, 0);
    
    // glActiveTexture(GL_TEXTURE1);
    // glBindTexture(GL_TEXTURE_2D, yawProgram.texture);
    // glUniform1i(tex1_loc, 1);

    // glUniform1f(ang_loc, ang);

    // glEnableVertexAttribArray(0);
    // glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, verts);
    // glDrawArrays(GL_TRIANGLES, 0, 6);
    // glDisableVertexAttribArray(0);

    glEnableVertexAttribArray(0);
    // Três retângulos: esquerda, centro, direita
    float center_x = 0.0f;
    float rect_width = 0.01f;
    float rect_height_center = 0.7f;
    float rect_height_small = 0.35f;
    float spacing = 0.1f;
    int num_rects_each_side = 7; // desenha de -0.7 até +0.7 (inclusive centro)

    // Desenha o retângulo central
    {
        float x0 = center_x - rect_width / 2.0f;
        float x1 = center_x + rect_width / 2.0f;
        float y0 = -rect_height_center / 2.0f;
        float y1 =  rect_height_center / 2.0f;
        float v[12] = {
            x0, y0,
            x1, y0,
            x1, y1,
            x0, y0,
            x1, y1,
            x0, y1
        };
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, v);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }

    // Desenha retângulos à esquerda e à direita do centro
    for (int side = -1; side <= 1; side += 2) { // -1 para esquerda, +1 para direita
        for (int i = 1; i <= num_rects_each_side; ++i) {
            float x = side * i * spacing;
            float height = ((i % 3) == 0) ? rect_height_center : rect_height_small;
            float x0 = x - rect_width / 2.0f;
            float x1 = x + rect_width / 2.0f;
            float y0 = -height / 2.0f;
            float y1 =  height / 2.0f;
            float v[12] = {
                x0, y0,
                x1, y0,
                x1, y1,
                x0, y0,
                x1, y1,
                x0, y1
            };
            glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, v);
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }
    }
    glDisableVertexAttribArray(0);

    auto glfinish_start = std::chrono::high_resolution_clock::now();
    glFinish();
    auto glfinish_end = std::chrono::high_resolution_clock::now();
    double glfinish_ms = std::chrono::duration<double, std::milli>(glfinish_end - glfinish_start).count();
    printf("glFinish took %.3f ms\n", glfinish_ms);

    char filename[64];
    snprintf(filename, sizeof(filename), "compositor_dummy_%d.ppm", frame_num++);
    // save_frame_ppm(filename, width, height);
}

void HudRenderer::draw_text(const char* text, float x, float y, float sx, float sy, int center) {
    // Calcular largura total do texto
    float width = 0.0f;
    if (center) {
        const char* p = text;
        while (*p) {
            if (*p >= 32 && *p < 128) {
                stbtt_bakedchar* b = &cdata[*p - 32];
                width += b->xadvance * sx;
            }
            p++;
        }
        x -= width / 2.0f; // Ajusta x para centralizar
    }

    glUseProgram(textProgram.program);
    glUniform3f(glGetUniformLocation(textProgram.program, "color"), 0, 1, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, font_tex);
    glUniform1i(glGetUniformLocation(textProgram.program, "font_tex"), 0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    while (*text) {
        if (*text >= 32 && *text < 128) {
            stbtt_bakedchar* b = &cdata[*text - 32];
            float x0 = x + b->xoff * sx;
            float y0 = y - b->yoff * sy;
            float x1 = x0 + (b->x1 - b->x0) * sx;
            float y1 = y0 - (b->y1 - b->y0) * sy;
            float s0 = b->x0 / 512.0f, t0 = b->y0 / 512.0f;
            float s1 = b->x1 / 512.0f, t1 = b->y1 / 512.0f;
            float verts[] = {
                x0, y0, s0, t0,
                x1, y0, s1, t0,
                x0, y1, s0, t1,
                x1, y1, s1, t1,
            };
            glEnableVertexAttribArray(0);
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), verts);
            glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), verts + 2);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
            glDisableVertexAttribArray(0);
            glDisableVertexAttribArray(1);
            x += b->xadvance * sx;
        }
        text++;
    }
}

void HudRenderer::draw_text_rot(const char* text, float x, float y, float sx, float sy, int center, float rot) {
    // Calcular largura total do texto
    float aspect = (float)width / (float)height;
    float width = 0.0f;
    if (center) {
        const char* p = text;
        while (*p) {
            if (*p >= 32 && *p < 128) {
                stbtt_bakedchar* b = &cdata[*p - 32];
                width += b->xadvance * sx;
            }
            p++;
        }
        x -= cosf(rot) * width / 2.0f;
        y -= sinf(rot) * width / 2.0f;
    }

    glUseProgram(textProgram.program);
    glUniform3f(glGetUniformLocation(textProgram.program, "color"), 1, 1, 1);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, font_tex);
    glUniform1i(glGetUniformLocation(textProgram.program, "font_tex"), 0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    while (*text) {
        if (*text >= 32 && *text < 128) {
            stbtt_bakedchar* b = &cdata[*text - 32];
            float x0 = b->xoff * sx;
            float y0 = -b->yoff * sy;
            float x1 = x0 + (b->x1 - b->x0) * sx;
            float y1 = y0 - (b->y1 - b->y0) * sy;

            // Rotaciona cada vértice em torno de (0,0)
            float vx[4] = { x0, x1, x0, x1 };
            float vy[4] = { y0, y0, y1, y1 };
            float verts[16];
            for (int i = 0; i < 4; ++i) {
                float xr = vx[i]*cosf(rot) - vy[i]*sinf(rot) + x;
                float yr = vx[i]*sinf(rot) + vy[i]*cosf(rot) + y;
                verts[i*4+0] = xr/aspect;
                verts[i*4+1] = yr;
            }
            float s0 = b->x0 / 512.0f, t0 = b->y0 / 512.0f;
            float s1 = b->x1 / 512.0f, t1 = b->y1 / 512.0f;
            verts[2] = s0; verts[3] = t0;
            verts[6] = s1; verts[7] = t0;
            verts[10] = s0; verts[11] = t1;
            verts[14] = s1; verts[15] = t1;

            glEnableVertexAttribArray(0);
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), verts);
            glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), verts + 2);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
            glDisableVertexAttribArray(0);
            glDisableVertexAttribArray(1);
            x += cosf(rot) * b->xadvance * sx;
            y += sinf(rot) * b->xadvance * sx;
        }
        text++;
    }
}

void HudRenderer::cleanup() {
    // Cleanup OpenGL resources
    glDeleteProgram(hudProgram.program);
    glDeleteProgram(textProgram.program);
}

int HudRenderer::render_dmabuf(int fd, int stride) {
    static bool k = 0;
    // printf("egl_display: %p, egl_surf: %p, egl_ctx: %p\n", egl_display, egl_surf, egl_ctx);
    if (k == 0) {
        if (eglMakeCurrent(egl_display, egl_surf, egl_surf, egl_ctx) == EGL_FALSE) {
            EGLint err = eglGetError();
            printf("1");
            printf("eglMakeCurrent failed: 0x%04x\n", err);
            return 0;
        }
        k = 1;
    }
    HudParams params = {};
    using namespace std::chrono;
    static auto start_time = steady_clock::now();
    auto now = steady_clock::now();
    tempo = duration_cast<duration<float>>(now - start_time).count();

    bool modo_teste = false; // Coloque como parâmetro ou variável de classe se preferir

    if (modo_teste) {
        // Preenche a textura de vídeo com azul (RGBA)
        std::vector<unsigned char> dummy(width * height * 4, 0);
        for (int i = 0; i < width * height; ++i) {
            dummy[i*4 + 2] = 255; // Azul
            dummy[i*4 + 3] = 255; // Alpha
        }
        glBindTexture(GL_TEXTURE_2D, video_tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, dummy.data());
    } else {
        // --- Fluxo normal com DMA-BUF ---
        if (video_egl_image) {
            if (eglDestroyImageKHR(egl_display, video_egl_image) == EGL_FALSE) {
                printf("eglDestroyImageKHR failed\n");
            }
        }
        EGLint attrs[] = {
            EGL_WIDTH, width,
            EGL_HEIGHT, height,
            EGL_LINUX_DRM_FOURCC_EXT, DRM_FORMAT_ARGB8888,
            EGL_DMA_BUF_PLANE0_FD_EXT, fd,
            EGL_DMA_BUF_PLANE0_OFFSET_EXT, 0,
            EGL_DMA_BUF_PLANE0_PITCH_EXT, stride,
            EGL_NONE
        };

        video_egl_image = eglCreateImageKHR(egl_display, EGL_NO_CONTEXT, EGL_LINUX_DMA_BUF_EXT, NULL, attrs);
        if (!video_egl_image) {
            printf("eglCreateImageKHR failed\n");
            EGLint err = eglGetError();
            printf("eglGetError: 0x%04x\n", err);
        }
        glBindTexture(GL_TEXTURE_2D, video_tex);
        glEGLImageTargetTexture2DOES(GL_TEXTURE_2D, video_egl_image);
        bo = gbm_bo_create(gbm, width, height, GBM_FORMAT_ARGB8888, GBM_BO_USE_RENDERING | GBM_BO_USE_LINEAR);
        
        if (!bo) {
            perror("gbm_bo_create");
            printf("Falha ao criar gbm_bo! errno=%d (%s)\n", errno, strerror(errno));
            while(1){}
            // Trate o erro, não continue!
        }
        fds = gbm_bo_get_fd(bo); // <-- ESTE fd será passado ao GStreamer
        EGLint attrs_out[] = {
            EGL_WIDTH, width,
            EGL_HEIGHT, height,
            EGL_LINUX_DRM_FOURCC_EXT, DRM_FORMAT_ARGB8888,
            EGL_DMA_BUF_PLANE0_FD_EXT, fds,
            EGL_DMA_BUF_PLANE0_OFFSET_EXT, 0,
            EGL_DMA_BUF_PLANE0_PITCH_EXT, gbm_bo_get_stride(bo),
            EGL_NONE
        };

        if (out_image) {
            if (eglDestroyImageKHR(egl_display, out_image) == EGL_FALSE) {
                printf("eglDestroyImageKHR out failed\n");
            }
        }
        
        out_image = eglCreateImageKHR(egl_display, EGL_NO_CONTEXT, EGL_LINUX_DMA_BUF_EXT, NULL, attrs_out);
        glBindTexture(GL_TEXTURE_2D, output_tex);
        glEGLImageTargetTexture2DOES(GL_TEXTURE_2D, out_image);
    }


    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, output_tex, 0);
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT);
    
    

    glUseProgram(hudProgram.program);

    glUniform1f(tempo_loc, tempo);

    
    if (video_tex_loc == -1) {
        printf("glGetUniformLocation(\"video_tex\") failed\n");
    } else {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, video_tex);
        glUniform1i(video_tex_loc, 0);
    }

    // HUD usa só atributo 0 (posição)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, verts);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glDisableVertexAttribArray(0);


    // Draw HUD elements
    drawFPS(params.fps);
    drawPitchLadder(params.pitch);
    drawRollIndicator(params.roll);
    drawFPM();
    drawHeadingTape(params.yaw);
    drawAltitudeBar(params.altitude);
    drawTASBar(params.tas);

    auto glfinish_start = std::chrono::high_resolution_clock::now();
    glFinish();


    
    auto glfinish_end = std::chrono::high_resolution_clock::now();
    double glfinish_ms = std::chrono::duration<double, std::milli>(glfinish_end - glfinish_start).count();
    printf("glFinish took %.3f ms\n", glfinish_ms);
    static int frame_count = 0;
    if (frame_count < 4) {
        char filename[64];
        snprintf(filename, sizeof(filename), "frame_%d.ppm", frame_count);
        save_frame_ppm(filename, width, height);
    }
    frame_count++;

    
    // gbm_bo_destroy(bo);
    return fds;
}

void HudRenderer::drawFPS(float fps) {
    draw_text("TESTE", 0.0f, 0.0f, sx, sy, 1);
}

void HudRenderer::drawPitchLadder(float pitch) {
    // Draw pitch ladder on the HUD
}

void HudRenderer::drawRollIndicator(float roll) {
    // Parâmetros do arco (iguais ao shader)
        float raio = 0.3f;
        float arco = 120 * M_PI / 180.0f; // mesmo valor do shader
        float angulo_central = tempo; // rotação do arco

        // Ângulos dos marcadores (em graus)
        int marcadores[] = {0, 10, 20, 30, 45, 60, -10, -20, -30, -45, -60};
        int n_marcadores = sizeof(marcadores)/sizeof(marcadores[0]);

        for (int m = 0; m < n_marcadores; ++m) {
            int ang = marcadores[m];
            float ang_rad = (90.0f + ang) * M_PI / 180.0f - angulo_central;
            float aspect = (float)width / (float)height;

            // --- Desenhar o número ---
            // Posição do número (um pouco mais para fora do arco)
            float num_r = raio + 0.22;
            
            float num_x = cos(ang_rad) * num_r;
            float num_y = sin(ang_rad) * num_r;

            char txt[8];
            snprintf(txt, sizeof(txt), "%d", abs(ang));
            // Rotacionar o texto: calcule o ângulo de rotação em radianos
            float rot = ang_rad - M_PI/2.0f; // para ficar "em pé" no arco

            // Função para desenhar texto rotacionado (veja abaixo)
            draw_text_rot(txt, num_x, num_y, sx, sy, 1, rot);
        }
}

void HudRenderer::drawFPM() {
    // Draw Flight Path Marker on the HUD
}

void HudRenderer::drawHeadingTape(float yaw) {
    float compass_y = 0.46f; // igual ao shader
    float compass_step = 5.0f;
    float compass_pitch = fmodf(sin(tempo/20) * 300.0f, 360.0f);
    float compass_pitch_step_floor = floorf(compass_pitch / compass_step);
    printf("compass_pitch = %f, compass_pitch_step_floor = %f\n", compass_pitch, compass_pitch_step_floor);
    float sx = .5f / width;
    float sy = .5f / height;
    float y = compass_y + 0.25f; // um pouco abaixo do compass

    for (float i = -35.0f; i <= 35.0f; i += compass_step) {
        // Cálculo idêntico ao shader para alinhar texto e linha

        float x = (i + compass_pitch_step_floor * compass_step - compass_pitch) / 25.0f;
        float x_ndc = x * height/width*2;

        // Cálculo do ângulo igual ao shader
        int32_t ang = fmodf(compass_pitch_step_floor * compass_step + i, 360.0f);
        if (ang < 0) ang += 360; // garantir positivo

        char txt[8];
        switch (ang)
        {
        case 0:
            snprintf(txt, sizeof(txt), "N");
            break;

        case 270:
            snprintf(txt, sizeof(txt), "L");
            break;

        case 90:
            snprintf(txt, sizeof(txt), "O");
            break;

        case 180:
            snprintf(txt, sizeof(txt), "S");
            break;
        
        default:
            snprintf(txt, sizeof(txt), "%d", ang); // mostra o valor do ângulo sem casas decimais
            break;
        }
        

        draw_text(txt, x_ndc, y, sx, sy, 1); // -0.04f para centralizar o texto
    }
}

void HudRenderer::drawAltitudeBar(float altitude) {
    // Draw altitude bar on the HUD
}

void HudRenderer::drawTASBar(float tas) {
    // Draw True Airspeed bar on the HUD
}