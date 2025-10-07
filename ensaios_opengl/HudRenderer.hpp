// HudRenderer.hpp
#ifndef HUD_RENDERER_HPP
#define HUD_RENDERER_HPP

#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <EGL/eglext.h>
#include <gbm.h>


#include "stb_truetype.h"

struct HudParams {
    float pitch;
    float roll;
    float yaw;
    float altitude;
    float tas;
    float fps;
};

struct GLProgram {
    GLuint program;
    const char* vertex_shader;
    const char* fragment_shader;
    GLuint texture;
    int width, height;
};

class HudRenderer {
public:
    HudRenderer(int width, int height);
    ~HudRenderer();

    void initOpenGL();
    void createProgramAndShaders(GLProgram *program, bool flag);
    int loadFont();
    void loadAtlas();
    void draw_text(const char* text, float x, float y, float sx, float sy, int center);
    void draw_text_rot(const char* text, float x, float y, float sx, float sy, int center, float rot);
    void cleanup();
    void drawFPS(float fps);
    void drawPitchLadder(float pitch);
    void drawRollIndicator(float roll);
    void drawFPM();
    void drawHeadingTape(float yaw);
    void drawAltitudeBar(float altitude);
    void drawTASBar(float tas);

    void createTextures();
    void createYawIndicatorTexture();
    void createPitchLadderTexture();

    void generateText(float ang, GLuint tex0_loc, GLuint tex1_loc, GLuint ang_loc);

    int render_dmabuf(int fd, int stride);
    int get_dmabuf_fd() const;
    gbm_bo* get_gbm_bo() const;
    void release_bo(gbm_bo* bo);

    int width, height;

    gbm_bo* bo;

    GLProgram hudProgram;
    GLProgram textProgram;

    GLProgram yawProgram;
    GLProgram pitchProgram;
    GLProgram compositorProgram;
    GLProgram genericProgram;

    GLint tempo_loc;
    GLint width_loc;
    GLint height_loc;
    GLint espessura_loc;
    GLint arco_loc;
    GLint espaco_loc;
    GLint linha_espessura_loc;
    GLint tam_linha_central_loc;
    GLint tam_linha_normal_loc;
    GLint max_pitch_loc;
    GLint cor_arco_loc;
    GLint cor_linhas_loc;
    float espaco = 0.12f;
    float linha_espessura = 0.0025f;
    float tam_linha_central = 0.33f;
    float tam_linha_normal = 0.12f;
    float max_pitch = 4.0f;
    float cor_arco[3] = {1.0f, 0.0f, 0.0f};
    float cor_linhas[3] = {1.0f, 0.0f, 0.0f};

    unsigned char ttf_buffer[1<<20], bitmap[512*512];

    stbtt_bakedchar cdata[96];

    GLuint font_tex;

    float tempo;

    float verts[12] = {
        -1, -1,  1, -1,  -1, 1,
        -1,  1,  1, -1,   1, 1
    };

    float sx;
    float sy;

    GLuint video_tex;

    // No private:
    EGLImageKHR video_egl_image = nullptr;
    EGLDisplay egl_display = EGL_NO_DISPLAY;
    EGLSurface egl_surf = EGL_NO_SURFACE;
    EGLContext egl_ctx = EGL_NO_CONTEXT;

    GLuint fbo = 0;           // Framebuffer object para renderização offscreen
    GLuint rendered_tex = 0;  // Textura associada ao FBO
    struct gbm_device* gbm = nullptr;
    struct gbm_surface* gbm_surf = nullptr;
    GLint video_tex_loc = -1;

    EGLImageKHR out_image;
    GLuint output_tex = 0;
    int fds;

private:
    struct Impl;
    Impl* impl_;
};

#endif // HUD_RENDERER_HPP