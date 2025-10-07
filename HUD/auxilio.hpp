#ifndef AUXILIO_HPP
#define AUXILIO_HPP

#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <EGL/eglext.h>
#include <iostream>
#include <cmath>
#include "stb_truetype.h"


const float pi = 3.14159265358979323846f;

extern GLuint pitchLadderVBO;
extern GLuint rollIndicatorVBO;
extern GLuint compassIndicatorVBO;

extern GLuint lineProgram;
extern GLuint posColorLoc;
extern GLuint colorLoc;
extern GLuint pitchLoc;
extern GLuint rollLoc;

extern GLuint aspectLoc;
extern GLint centerLoc;

extern unsigned char ttf_buffer[1<<20], bitmap[512*512];
extern stbtt_bakedchar cdata[96];
extern GLuint font_tex;
extern float tempo;
extern float verts[12];
extern float sx;
extern float sy;

/*=============================== Line Program ===============================*/


/*=============================== Text Program ===============================*/

struct GLProgram {
    GLuint program;
    const char* vertex_shader;
    const char* fragment_shader;
    GLuint texture;
    GLuint texLoc;
    GLuint texCoordLoc;
    GLuint colorLoc;
    GLuint posLoc;
};

extern GLProgram textProgram;


/*=============================== Pitch Ladder ===============================*/

// Máximo de graus do pitch ladder (será de -PitchLadderMaxDeg a PitchLadderMaxDeg)
#define PitchLadderMaxDeg 50
// Passo de graus do pitch ladder
#define PitchLadderDegStep 5



// Comprimento da linha horizontal principal (somente um dos lados)
#define PitchLadderHorizontalPrincipalLineLenght  0.45f
// Comprimento da linha horizontal secundária (somente um dos lados)
#define PitchLadderHorizontalSecondLineLenght 0.3f
// Comprimento da separação horizontal (separação total entre as linhas da esquerda e direita)
#define PitchLadderHorizontalSeparation 0.1f
// Distância entre linhas verticais
#define PitchLadderLineDistance 0.2f
// Comprimento da linha vertical
#define PitchLadderVerticalLineLength 0.02
// Razão entre a distância do passo e o passo do degrau
#define PitchLadderStepRatio (PitchLadderLineDistance/PitchLadderDegStep)



// Quantidade de linhas horizontais
// Utilizou-se 4 linhas (pares iguais) para o pitch = 0 somente para adequação de código
#define PitchLadderHorizontalLines ((2*2*int(PitchLadderMaxDeg/PitchLadderDegStep)) + (2*2))
// Quantidade de linhas verticais
#define PitchLadderVerticalLines (PitchLadderHorizontalLines - (2*2))
// Quantidade total de linhas
#define PitchLadderLines (PitchLadderHorizontalLines + PitchLadderVerticalLines)
// Quantidade de pontos
#define PitchLadderPoints (PitchLadderLines * 2)
// Lado do quadrado de exibição do pitch ladder
#define PitchLadderQuadSide 0.6f


/*=============================== Roll Indicator ===============================*/

// Máximo de graus do roll indicator (será de -RollIndicatorMaxDeg a RollIndicatorMaxDeg)
#define RollIndicatorMaxDeg 60
// Passo de graus do roll indicator
#define RollIndicatorDegStep 15



// Raio do círculo central do indicador de roll
#define RollIndicatorRadiusCenter 0
// Raio maior do círculo do indicador de roll
#define RollIndicatorRadiusMajor 0.9
// Raio menor do círculo do indicador de roll (linha mais comprida)
#define RollIndicatorRadiusMinor 0.85
// Raio menor do círculo do indicador de roll (linha mais curta)
#define RollIndicatorRadiusMinorSecondary ((RollIndicatorRadiusMinor + RollIndicatorRadiusMajor)/2)



// Quantidade de linhas do indicador de roll
#define RollIndicatorLines (2*(RollIndicatorMaxDeg/RollIndicatorDegStep) + 1)
// Quantidade de pontos do indicador de roll
#define RollIndicatorPoints (RollIndicatorLines * 2)

/*=============================== Compass Indicator ===============================*/

// Máximo de graus do indicador de bússola (será de 0 a CompassIndicatorMaxDeg)
#define CompassIndicatorMaxDeg 360
// Passo de graus do indicador de bússola
#define CompassIndicatorDegStep 15



// Distância do centro do círculo do indicador de bússola ao centro da imagem
#define CompassIndicatorRadiusCenter -0.98
// Raio maior do círculo do indicador de bússola
#define CompassIndicatorRadiusMajor 0.2
// Raio menor do círculo do indicador de bússola (linha mais comprida)
#define CompassIndicatorRadiusMinor 0.15
// Raio menor do círculo do indicador de bússola (linha mais curta)
#define CompassIndicatorRadiusMinorSecondary ((CompassIndicatorRadiusMinor + CompassIndicatorRadiusMajor)/2)



// Quantidade de linhas do indicador de bússola
#define CompassIndicatorLines ((CompassIndicatorMaxDeg/CompassIndicatorDegStep))
// Quantidade de pontos do indicador de bússola
#define CompassIndicatorPoints (CompassIndicatorLines * 2)

/*=============================== W Central ===============================*/

// Comprimento da linha horizontal do W central (somente um dos lados)
#define WCentralHorizontalLinesLength 0.045f
// Largura do W central
#define WCentralWWidth 0.03f
// Altura do W central
#define WCentralWHeight 0.015f
// Quantidade de linhas do W central
#define WCentralLines 4
// Quantidade de pontos do W central
#define WCentralPoints (WCentralLines * 2)

/*=============================== CompassTrianglePoints ===============================*/

// Pontos do triângulo do indicador de bússola
#define CompassTrianglePoints 3
// Altura do triângulo do indicador de bússola
#define CompassTriangleHeight 0.03f
// Base do triângulo do indicador de bússola (metade)
#define CompassTriangleBaseHalf 0.015f
// Distância do triângulo do indicador de bússola ao círculo
#define CompassTriangleDistanceFromCircle 0.005f

/*=============================== RollTrianglePoints ===============================*/

// Pontos do triângulo do indicador de roll
#define RollTrianglePoints 3
// Altura do triângulo do indicador de roll
#define RollTriangleHeight 0.03f
// Base do triângulo do indicador de roll (metade)
#define RollTriangleBaseHalf 0.015f
// Distância do triângulo do indicador de roll ao círculo
#define RollTriangleDistanceFromCircle 0.005f

/*=============================== Font ===============================*/

#define FONT_SIZE 24






void createRollIndicatorLines();
void createPitchLadderLines();
void createCompassIndicatorLines();
void createWCenterLines();
void createTriangles();

int loadFont();
void loadAtlas();
void draw_text(const char* text, float aspect, float x, float y, float sx, float sy, bool center, float rot_angle, float center_x, float center_y, const uint8_t * color);
void drawPitchIndicator(float pitch, float roll, float aspect, GLuint vbo, float center);
void drawRollIndicator(float roll, float aspect, GLuint vbo, float center);
void drawCompassIndicator(float compass, float aspect, GLuint vbo, int Lines, float center);
void drawWCenterLines(float aspect);
void drawCompassTriangle(float aspect);
void drawTriangleRoll(float aspect, float roll);

struct HudStaticText {
    std::string texto;
    float x, y;      // Posição centralizada desejada (NDC)
    float sx, sy;    // Escala
    float width;     // Largura calculada
    int center;      // 1 para centralizar, 0 para não
    float rot;       // Rotação em radianos
    uint8_t color[3];// Cor RGB normalizada (0~1)
};

struct HudTextTexture {
    GLuint texture = 0;
    int texWidth = 0, texHeight = 0;
    float widthNDC = 0, heightNDC = 0;
    float x = 0, y = 0;
};

HudTextTexture create_text_texture(const char* text, float sx, float sy, uint8_t* color, int screenWidth, int screenHeight);

void draw_text_texture(const HudTextTexture& t, float aspect, int screenWidth, int screenHeight);


#endif // AUXILIO_HPP