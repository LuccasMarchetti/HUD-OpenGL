

#define STB_TRUETYPE_IMPLEMENTATION
#include "auxilio.hpp"

#include "../python_connection/socket_connection.hpp"


extern SocketConnection socketConnection;

#include <gst/gst.h>
#include <gst/gl/gl.h>
#include <gst/gl/gstgldisplay.h>
#include <gst/gl/gstglcontext.h>
#include <gst/gl/gstglwindow.h>
#include <gst/gl/gstglfilter.h>
#include <GLES2/gl2.h>
#include <chrono>
#include <vector>

#include "shaders/tex_fragment.h"
#include "shaders/tex_vertex.h"

GLuint pitchLadderVBO = 0;
GLuint rollIndicatorVBO = 0;
GLuint compassIndicatorVBO = 0;
GLuint wCentralVBO = 0;
GLuint trianglesVBO = 0;
GLuint RollTriangleVBO = 0;

GLfloat pitchLadderLines[2*PitchLadderPoints];
GLfloat compassIndicatorLines[2*CompassIndicatorPoints];
GLfloat wCentralLines[2*WCentralPoints] = {
    -WCentralHorizontalLinesLength - WCentralWWidth/2, 0.0f,
    -WCentralWWidth/2, 0.0f,
    -WCentralWWidth/2, 0.0f,
    0.0f, -(-WCentralWHeight),
    0.0f, -(-WCentralWHeight),
    WCentralWWidth/2, 0.0f,
    WCentralWWidth/2, 0.0f,
    WCentralHorizontalLinesLength + WCentralWWidth/2, 0.0f
};

GLfloat triangles[2*CompassTrianglePoints] = {
    // Triângulo do indicador de bússola
    0.0f, -(CompassIndicatorRadiusCenter + CompassIndicatorRadiusMinor - CompassTriangleDistanceFromCircle),
    -CompassTriangleBaseHalf, -(CompassIndicatorRadiusCenter + CompassIndicatorRadiusMinor - CompassTriangleDistanceFromCircle - CompassTriangleHeight),
    CompassTriangleBaseHalf, -(CompassIndicatorRadiusCenter + CompassIndicatorRadiusMinor - CompassTriangleDistanceFromCircle - CompassTriangleHeight)
};

GLfloat RollTriangle[2*RollTrianglePoints] = {
    // Triângulo do indicador de roll
    0.0f, -(RollIndicatorRadiusCenter + RollIndicatorRadiusMinor - RollTriangleDistanceFromCircle),
    -RollTriangleBaseHalf, -(RollIndicatorRadiusCenter + RollIndicatorRadiusMinor - RollTriangleDistanceFromCircle - RollTriangleHeight),
    RollTriangleBaseHalf, -(RollIndicatorRadiusCenter + RollIndicatorRadiusMinor - RollTriangleDistanceFromCircle - RollTriangleHeight)
};


GLuint lineProgram = 0;
GLuint posColorLoc = 0;
GLuint colorLoc = 0;
GLuint pitchLoc = 0;
GLuint rollLoc = 0;

GLuint aspectLoc = 0;
GLint centerLoc = 0;

GLProgram textProgram;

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

// Função para rotacionar um ponto (x, y) em torno de (cx, cy) por um ângulo rot (radianos)
void rotate_point(float x, float y, float cx, float cy, float rot, float& xr, float& yr) {
    float dx = x - cx;
    float dy = y - cy;
    xr = dx * cosf(rot) - dy * sinf(rot) + cx;
    yr = dx * sinf(rot) + dy * cosf(rot) + cy;
}


void draw_text_texture(const HudTextTexture& t, float aspect) {
    // Usa o mesmo shader de texto já carregado (textProgram)
    glUseProgram(textProgram.program);

    // Define uniforms (ajuste conforme seu shader)
    glUniform3f(textProgram.colorLoc, 0, 1, 0); // cor (pode ser parâmetro)
    glUniform1f(glGetUniformLocation(textProgram.program, "aspect"), aspect);
    glUniform2f(glGetUniformLocation(textProgram.program, "center"), 0, 0);
    glUniform1f(glGetUniformLocation(textProgram.program, "rot"), 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, t.texture);
    glUniform1i(textProgram.texLoc, 0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Monta um quad para desenhar a textura na posição desejada (NDC)
    float x0 = t.x - t.widthNDC/2;
    float y0 = t.y - t.heightNDC/2;
    float x1 = t.x + t.widthNDC/2;
    float y1 = t.y + t.heightNDC/2;

    float verts[] = {
        x0, y0, 0.0f, 1.0f,
        x1, y0, 1.0f, 1.0f,
        x0, y1, 0.0f, 0.0f,
        x1, y1, 1.0f, 0.0f
    };

    glEnableVertexAttribArray(textProgram.posLoc);
    glEnableVertexAttribArray(textProgram.texCoordLoc);
    glVertexAttribPointer(textProgram.posLoc, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), verts);
    glVertexAttribPointer(textProgram.texCoordLoc, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), verts + 2);

    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    glDisableVertexAttribArray(textProgram.posLoc);
    glDisableVertexAttribArray(textProgram.texCoordLoc);
}

/*=============================== Pitch Ladder ===============================*/

void createPitchLadderLines(){
	int8_t lado = -1;  // Esquerda: -1 | Direita: 1
	uint16_t pointCounter = 0;
	float altura = -PitchLadderMaxDeg/PitchLadderDegStep * PitchLadderLineDistance;
	for (int16_t i = -(PitchLadderLines)/2; i < (PitchLadderLines)/2; i++) {
        // Desenhar linhas centrais
        // Utilizou-se 4 linhas (pares iguais) somente para adequação de código
		if (i >= -2 && i <= 1) {
			pitchLadderLines[pointCounter*2] = lado * (PitchLadderHorizontalPrincipalLineLenght + 
				PitchLadderHorizontalSeparation);
			pitchLadderLines[pointCounter*2 + 1] = 0;
			pointCounter++;
			pitchLadderLines[pointCounter*2] = lado * (PitchLadderHorizontalSeparation);
			pitchLadderLines[pointCounter*2 + 1] = 0;
			pointCounter++;
			lado = -lado;
			// Inverte a altura para a linha central
			if (i == -1) {
				altura += PitchLadderLineDistance;
			}
		} else {
			if (pointCounter/2 % 2 == 0) {
				pitchLadderLines[pointCounter*2] = lado * (PitchLadderHorizontalSecondLineLenght + 
					PitchLadderHorizontalSeparation);
				pitchLadderLines[pointCounter*2 + 1] = (altura);
				pointCounter++;
				pitchLadderLines[pointCounter*2] = lado * (PitchLadderHorizontalSeparation);
				pitchLadderLines[pointCounter*2 + 1] = (altura);
				pointCounter++;
			}
			else {
				// Desenhar linhas verticais ao lado das linhas horizontais
				pitchLadderLines[pointCounter*2] = lado * (PitchLadderHorizontalSecondLineLenght + 
					PitchLadderHorizontalSeparation);
				pitchLadderLines[pointCounter*2 + 1] = (altura);
				pointCounter++;
				pitchLadderLines[pointCounter*2] = lado * (PitchLadderHorizontalSecondLineLenght + 
					PitchLadderHorizontalSeparation);
				pitchLadderLines[pointCounter*2 + 1] = (altura + 
				(altura < 0 ? 1 : -1 ) * PitchLadderVerticalLineLength);
				pointCounter++;
				lado = -lado;
			}

			if (pointCounter/2 % 4 == 0) {
				altura += PitchLadderLineDistance;
			}
		}
	}

	glGenBuffers(1, &pitchLadderVBO);
	glBindBuffer(GL_ARRAY_BUFFER, pitchLadderVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(pitchLadderLines), pitchLadderLines, GL_STATIC_DRAW);
}

/*=============================== Roll Indicator ===============================*/

void createRollIndicatorLines(){
	GLfloat rollIndicatorLines[2*RollIndicatorPoints];
	uint16_t pointCounter = 0;
    // Varre as linhas do indicador de roll para preencher o array
	for (uint8_t i = 0; i < RollIndicatorLines; i++) {
		float angle = -RollIndicatorMaxDeg + i * RollIndicatorDegStep;
        // Ponto externo do círculo
		rollIndicatorLines[pointCounter*2] = RollIndicatorRadiusMajor * sin(2*pi/360*angle);
		rollIndicatorLines[pointCounter*2 + 1] = -(RollIndicatorRadiusCenter + RollIndicatorRadiusMajor * cos(2*pi/360*angle));
		pointCounter++;
        // Ponto interno do círculo
		rollIndicatorLines[pointCounter*2] = (int(angle) % 30 == 0 ? 
		RollIndicatorRadiusMinor : RollIndicatorRadiusMinorSecondary) * sin(2*pi/360*angle);
		rollIndicatorLines[pointCounter*2 + 1] = -(RollIndicatorRadiusCenter + 
		(int(angle) % 30 == 0 ? RollIndicatorRadiusMinor : RollIndicatorRadiusMinorSecondary) * cos(2*pi/360*angle));
		pointCounter++;
	}
	glGenBuffers(1, &rollIndicatorVBO);
	glBindBuffer(GL_ARRAY_BUFFER, rollIndicatorVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(rollIndicatorLines), rollIndicatorLines, GL_STATIC_DRAW);
}

/*=============================== Compass Indicator ===============================*/

void createCompassIndicatorLines(){
	uint16_t pointCounter = 0;

    // Varre as linhas do indicador de bússola para preencher o array
	for (uint16_t i = 0; i < CompassIndicatorLines; i++) {
        // Calcula o ângulo em graus
		float angle = i * CompassIndicatorDegStep;

        // Ponto externo do círculo
		compassIndicatorLines[pointCounter*2] = CompassIndicatorRadiusMajor * sin(pi/180.0*angle);
		compassIndicatorLines[pointCounter*2 + 1] = -(CompassIndicatorRadiusCenter + CompassIndicatorRadiusMajor * cos(pi/180.0*angle));
		pointCounter++;
        // Ponto interno do círculo
		compassIndicatorLines[pointCounter*2] = (i % 3 == 0 ? 
		CompassIndicatorRadiusMinor : CompassIndicatorRadiusMinorSecondary) * sin(pi/180.0*angle);
		compassIndicatorLines[pointCounter*2 + 1] = -(CompassIndicatorRadiusCenter + 
		(i % 3 == 0 ? CompassIndicatorRadiusMinor : CompassIndicatorRadiusMinorSecondary) * cos(pi/180.0*angle));
		pointCounter++;
	}

	glGenBuffers(1, &compassIndicatorVBO);
	glBindBuffer(GL_ARRAY_BUFFER, compassIndicatorVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(compassIndicatorLines), compassIndicatorLines, GL_STATIC_DRAW);
}

/*=============================== W Central ===============================*/

void createWCenterLines() {
	glGenBuffers(1, &wCentralVBO);
	glBindBuffer(GL_ARRAY_BUFFER, wCentralVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(wCentralLines), wCentralLines, GL_STATIC_DRAW);
}

void createTriangles() {
    glGenBuffers(1, &trianglesVBO);
    glBindBuffer(GL_ARRAY_BUFFER, trianglesVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(triangles), triangles, GL_STATIC_DRAW);
}

void createRollTriangle() {
    glGenBuffers(1, &RollTriangleVBO);
    glBindBuffer(GL_ARRAY_BUFFER, RollTriangleVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(RollTriangle), RollTriangle, GL_STATIC_DRAW);
}

/*=============================== Gerador de Texto dos Indicadores ===========================*/

void draw_text(const char* text, float aspect, float x, float y, float sx, float sy, bool center, float rot_angle, float center_x, float center_y, const uint8_t * color) {
    // Calcular largura e altura total do texto para centralizar se necessário
    float width = 0.0f;
    float max_height = 0.0f;
    if (center) {
        const char* p = text;
        while (*p) {
            if (*p >= 32 && *p < 128) {
                stbtt_bakedchar* b = &cdata[*p - 32];
                width += b->xadvance * sx;
                float char_height = (b->y1 - b->y0) * sy;
                if (fabs(char_height) > max_height) max_height = fabs(char_height);
            }
            p++;
        }
        x -= width / 2.0f;   // Centraliza em X
        y += max_height / 2.0f; // Centraliza em Y (ajuste de sinal se necessário)
    }

    glUseProgram(textProgram.program);
    glUniform3f(glGetUniformLocation(textProgram.program, "color"), color[0], color[1], color[2]);
    glUniform2f(glGetUniformLocation(textProgram.program, "center"), center_x, center_y);
    glUniform1f(glGetUniformLocation(textProgram.program, "rot"), rot_angle);
    glUniform1f(glGetUniformLocation(textProgram.program, "aspect"), aspect);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textProgram.texture);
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

void drawPitchLadderText(float pitch, float roll, float aspect, float sx, float sy, int ultimaLinha) {

    uint8_t color_text[3] = {0, 1, 0};


    for (int i = ultimaLinha; i < ultimaLinha + (PitchLadderQuadSide/PitchLadderLineDistance)*2 - 1; i += 1) {

        if (i == 0) continue;

        int idx = ((i + PitchLadderMaxDeg/PitchLadderDegStep)*16);

        if (idx >= PitchLadderPoints * 2) continue;

        float x0 = pitchLadderLines[idx + 0];
        float y0 = pitchLadderLines[idx + 1];
        float x1 = pitchLadderLines[idx + 8];
        float y1 = pitchLadderLines[idx + 9];

        float x_right = x1 + 0.04f;
        float y_right = -y1;
        float x_left = x0 - 0.04f;
        float y_left = -y0;


        y_right += pitch * PitchLadderStepRatio;
        y_left  += pitch * PitchLadderStepRatio;

        // Centro de rotação (normalmente 0,0)
        char buf[8];
        snprintf(buf, sizeof(buf), "%d", i*5);

        // Centralizado e rotacionado em torno do centro do HUD
        draw_text(buf, aspect, x_right*aspect, y_right, sx, sy, true, roll, 0.0f, 0.0f, color_text);
        draw_text(buf, aspect, x_left*aspect, y_left, sx, sy, true, roll, 0.0f, 0.0f, color_text);

        // Se quiser sem centralizar e rotacionar em torno do próprio texto:
        // draw_text(buf, aspect, xr, yr, sx, sy, false, roll, xr, yr, color_text);
        // draw_text(buf, aspect, xl, yl, sx, sy, false, roll, xl, yl, color_text);
    }
}

/*=============================== Gerador dos Indicadores ===============================*/

void drawPitchIndicator(float pitch, float roll, float aspect, GLuint vbo, float center) {
    glUseProgram(lineProgram);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
    
    glEnableVertexAttribArray(posColorLoc);
    glVertexAttribPointer(posColorLoc, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glUniform4f(colorLoc, 0.0f, 1.0f, 0.0f, 1.0f);  // Verde
	glUniform1f(rollLoc, roll);
	glUniform1f(pitchLoc, -pitch);
	glUniform1f(aspectLoc, aspect);
	glUniform2f(centerLoc, 0.0f, center);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glLineWidth(2.0f);

    int ultimaLinha = floorf(pitch/float(PitchLadderDegStep) - PitchLadderQuadSide/(PitchLadderLineDistance*2));
    int ultimoIndice = PitchLadderPoints - ((ultimaLinha + PitchLadderMaxDeg/PitchLadderDegStep)*8);
    ultimoIndice = ultimoIndice < 0 ? 0 : ultimoIndice;
    int size = ((PitchLadderQuadSide/PitchLadderLineDistance)*2-1)*8;
    if (ultimoIndice - size < 0) {
        size = ultimoIndice;
    }
    glDrawArrays(GL_LINES, ultimoIndice-size, size);
    glDisableVertexAttribArray(posColorLoc);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    drawPitchLadderText(pitch, roll, aspect, sx, sy, ultimaLinha);
}

void drawRollIndicator(float roll, float aspect, GLuint vbo, float center) {

    glUseProgram(lineProgram);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    
    glEnableVertexAttribArray(posColorLoc);
    glVertexAttribPointer(posColorLoc, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glUniform4f(colorLoc, 0.0f, 1.0f, 0.0f, 1.0f);  // Verde
    glUniform1f(rollLoc, roll);
    glUniform1f(pitchLoc, 0.0f);
    glUniform1f(aspectLoc, aspect);
    glUniform2f(centerLoc, 0.0f, center);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glLineWidth(2.0f);
    
    glDrawArrays(GL_LINES, 0, RollIndicatorPoints);
    glDisableVertexAttribArray(posColorLoc);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void drawCompassIndicator(float compass, float aspect, GLuint vbo, int Lines, float center) {
    glUseProgram(lineProgram);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    
    glEnableVertexAttribArray(posColorLoc);
    glVertexAttribPointer(posColorLoc, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glUniform4f(colorLoc, 0.0f, 1.0f, 0.0f, 1.0f);  // Verde
    glUniform1f(rollLoc, -compass);
    glUniform1f(pitchLoc, 0.0f);
    glUniform1f(aspectLoc, aspect);
    glUniform2f(centerLoc, 0.0f, center);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glLineWidth(2.0f);

    glDrawArrays(GL_LINES, 0, Lines * 2);
    glDisableVertexAttribArray(posColorLoc);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // for (uint32_t i = 0; i < CompassIndicatorLines; i++) {
    //     float angle = i * CompassIndicatorDegStep - fmod(0*360/(2*pi), 360);
    //     if (int(angle) % 30 == 0) {
    //         char directions[12][4] = {"N", "3", "6", "E", "12", "15", "S", "21", "24", "W", "30", "33"};
    //         float x = sin(2*pi/360*angle + (compass-fmod(0.5 * 30, 360) * (2 * pi / 360))) * CompassIndicatorRadiusMajor*aspect*1.1-0.011f;
    //         float y = -CompassIndicatorRadiusCenter - cos(2*pi/360*angle + (compass-fmod(0.5 * 30, 360) * (2 * pi / 360))) * CompassIndicatorRadiusMajor*1.1 + 0.012f;
    //         // Centro de rotação (normalmente 0,0)
    //         float cx = 0.0f, cy = 0.0f;
    //         float xr, yr;
    //         uint8_t color_text[3] = {0, 1, 0}; // Cor verde
    //         draw_text(directions[int(angle)/30], aspect, x, y, sx, sy, 1, 0, color_text);
    //     }
    // }
    drawCompassTriangle(aspect);
    const char* compass_labels[] = {"N", "3", "6", "E", "12", "15", "S", "21", "24", "W", "30", "33"};

    for (int i = 0; i < 12; ++i) {
        float angle = i * 30.0f - (compass * 180.0f / M_PI);
        float rad = angle * (M_PI / 180.0f);
        float x = 0;
        float y = -CompassIndicatorRadiusCenter - CompassIndicatorRadiusMajor * 1.1f;
        uint8_t color_text[3] = {0, 1, 0};
        draw_text(compass_labels[i], aspect, x, y, sx, sy, true, rad, 0.0f, -CompassIndicatorRadiusCenter, color_text);
    }
}

void drawWCenterLines(float aspect) {
    glUseProgram(lineProgram);
    glBindBuffer(GL_ARRAY_BUFFER, wCentralVBO);

    glEnableVertexAttribArray(posColorLoc);
    glVertexAttribPointer(posColorLoc, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glUniform4f(colorLoc, 0.0f, 1.0f, 0.0f, 1.0f);  // Verde
    glUniform1f(rollLoc, 0.0f);
    glUniform1f(pitchLoc, 0.0f);
    glUniform1f(aspectLoc, aspect);
    glUniform2f(centerLoc, 0.0f, 0.0f);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glLineWidth(2.0f);

    glDrawArrays(GL_LINES, 0, 2 * WCentralLines);
    glDisableVertexAttribArray(posColorLoc);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void drawCompassTriangle(float aspect) {
    glUseProgram(lineProgram);
    glBindBuffer(GL_ARRAY_BUFFER, trianglesVBO);

    glEnableVertexAttribArray(posColorLoc);
    glVertexAttribPointer(posColorLoc, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glUniform4f(colorLoc, 0.0f, 1.0f, 0.0f, 1.0f);  // Vermelho
    glUniform1f(rollLoc, 0.0f);
    glUniform1f(pitchLoc, 0.0f);
    glUniform1f(aspectLoc, aspect);
    glUniform2f(centerLoc, 0.0f, 0.0f);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glLineWidth(2.0f);

    glDrawArrays(GL_TRIANGLES, 0, CompassTrianglePoints + RollTrianglePoints);
    glDisableVertexAttribArray(posColorLoc);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void drawTriangleRoll(float aspect, float roll) {
    glUseProgram(lineProgram);

    glBindBuffer(GL_ARRAY_BUFFER, RollTriangleVBO);
    glEnableVertexAttribArray(posColorLoc);
    glVertexAttribPointer(posColorLoc, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glUniform4f(colorLoc, 0.0f, 1.0f, 0.0f, 1.0f);  // Vermelho
    glUniform1f(rollLoc, 0.0f);
    glUniform1f(pitchLoc, 0.0f);
    glUniform1f(aspectLoc, aspect);
    glUniform2f(centerLoc, 0.0f, 0.0f);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glLineWidth(2.0f);

    glDrawArrays(GL_TRIANGLES, 0, RollTrianglePoints);
    glDisableVertexAttribArray(posColorLoc);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

int loadFont(){
    // --- stb_truetype: carregar fonte e gerar atlas ---
    FILE* f = fopen("arial.ttf", "rb");
    if (!f) { printf("Fonte arial.ttf não encontrada!\n"); return 1; }
    fread(ttf_buffer, 1, 1<<20, f);
    fclose(f);
    int result = stbtt_BakeFontBitmap(ttf_buffer, 0, 62.0f, bitmap, 512, 512, 32, 96, cdata);
    if (result < 0) {
        std::cerr << "Falha ao gerar atlas de fonte: " << result << std::endl;
        return result;
    }
    return 0;
}

void loadAtlas(){
    // Geração da textura do atlas de fonte
    glGenTextures(1, &textProgram.texture);
    GLenum err = glGetError();
    if (textProgram.texture == 0 || err != GL_NO_ERROR) {
        printf("Falha ao gerar textura de fonte! glGenTextures error: 0x%04x\n", err);
    }

    glBindTexture(GL_TEXTURE_2D, textProgram.texture);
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

std::vector<HudStaticText> hud_texts;

float calc_text_width(const char* text, float sx) {
    float width = 0.0f;
    while (*text) {
        if (*text >= 32 && *text < 128) {
            stbtt_bakedchar* b = &cdata[*text - 32];
            width += b->xadvance * sx;
        }
        text++;
    }
    return width;
}

extern "C" int client_draw(GstElement* object, guint texture, guint width, guint height, void* data) {

	static auto last_time = std::chrono::steady_clock::now();
	static int frame_count = 0;

	frame_count++;
	auto now = std::chrono::steady_clock::now();
	auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - last_time).count();

	if (elapsed >= 1) {
		std::cout << "FPS: " << frame_count / elapsed << std::endl;
		frame_count = 0;
		last_time = now;
	}
    static GLuint program = 0;
    
    static GLuint positionLoc, texCoordLoc, textureLoc;
    static GLuint vbo = 0;
    
	static float aspect = 0;

    if (texture == 0) {
        std::cerr << "Error: Texture is not valid." << std::endl;
        return -1;
    }

    auto compile_shader = [](GLenum type, const char* src) -> GLuint {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &src, nullptr);
        glCompileShader(shader);
        GLint compiled;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
        if (!compiled) {
            char log[512];
            glGetShaderInfoLog(shader, 512, nullptr, log);
            printf("Shader compile error: %s\n", log);
            return 0;
        }
        return shader;
    };

    // === SHADER da câmera ===
    if (program == 0) {
		aspect = float(height)/float(width);
		std::cout << aspect << std::endl;
        const char* vertexShaderSource = R"(
            #version 100
            attribute vec2 a_position;
            attribute vec2 a_texCoord;
            varying vec2 v_texCoord;
            void main() {
                gl_Position = vec4(a_position, 0.0, 1.0);
                v_texCoord = a_texCoord;
            }
        )";

		const char* fragmentShaderSource = R"(
            #version 100
			precision mediump float;
			varying vec2 v_texCoord;
			uniform sampler2D u_texture;
			vec4 u_filterColor = vec4(199.0/255.0, 0.3, 255.0/255.0, 255.0/255.0); // cor do filtro (RGBA)

			void main() {
			vec4 texColor = texture2D(u_texture, v_texCoord);
			// Multiplica a cor do filtro pela cor da textura
			gl_FragColor = texColor * u_filterColor;;
			}
		)";

        GLuint vertShader = compile_shader(GL_VERTEX_SHADER, vertexShaderSource);
        GLuint fragShader = compile_shader(GL_FRAGMENT_SHADER, fragmentShaderSource);

        program = glCreateProgram();
        glAttachShader(program, vertShader);
        glAttachShader(program, fragShader);
        glLinkProgram(program);

        GLint linked = 0;
        glGetProgramiv(program, GL_LINK_STATUS, &linked);
        if (!linked) {
            char log[512];
            glGetProgramInfoLog(program, 512, nullptr, log);
            printf("Erro ao linkar o shader program: %s\n", log);
            return -1;
        }

        positionLoc = glGetAttribLocation(program, "a_position");
        texCoordLoc = glGetAttribLocation(program, "a_texCoord");
        textureLoc  = glGetUniformLocation(program, "u_texture");

        GLfloat quad[] = {
            -1.0f, -1.0f, 0.0f, 1.0f,
             1.0f, -1.0f, 1.0f, 1.0f,
             1.0f,  1.0f, 1.0f, 0.0f,
            -1.0f,  1.0f, 0.0f, 0.0f
        };
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    }

    // === SHADER de rotação e translação ===
    if (lineProgram == 0) {
		std::string vertexShader = 
            "#version 100\n"
			"attribute vec2 a_position;\n"
			"uniform vec2 center;\n"
			"uniform float pitch;\n"
			"uniform float roll;\n"
			"uniform float aspect;\n"
			"void main() {\n"
			"    float rollAngle = roll;\n"
			"    float s = sin(rollAngle);\n"
			"    float c = cos(rollAngle);\n"
			"    vec2 pos = a_position - center - vec2(0.0, pitch * " + std::to_string(PitchLadderStepRatio) + ");\n"
			"    vec2 rotated = vec2(\n"
			"        pos.x * c - pos.y * s,\n"
			"        pos.x * s + pos.y * c\n"
			"    ) + center;\n"
			"    rotated.x *= aspect;\n"
			"    gl_Position = vec4(rotated, 0.0, 1.0);\n"
			"}\n";

        const char* fragmentShader = R"(
            #version 100
            precision mediump float;
            uniform vec4 u_color;
            void main() {
                gl_FragColor = u_color;
            }
        )";

        GLuint vert = compile_shader(GL_VERTEX_SHADER, vertexShader.c_str());
        std::cout << "vertex line" << std::endl;
        GLuint frag = compile_shader(GL_FRAGMENT_SHADER, fragmentShader);
        std::cout << "fragment line" << std::endl;

        lineProgram = glCreateProgram();
        glAttachShader(lineProgram, vert);
        glAttachShader(lineProgram, frag);
        glLinkProgram(lineProgram);

        posColorLoc = glGetAttribLocation(lineProgram, "a_position");
        colorLoc = glGetUniformLocation(lineProgram, "u_color");
		pitchLoc = glGetUniformLocation(lineProgram, "pitch");
		rollLoc = glGetUniformLocation(lineProgram, "roll");
		aspectLoc = glGetUniformLocation(lineProgram, "aspect");
		centerLoc = glGetUniformLocation(lineProgram, "center");
		
		createRollIndicatorLines();
		createPitchLadderLines();
		createCompassIndicatorLines();
		createWCenterLines();
		createTriangles();
        createRollTriangle();
    }
    
	if (textProgram.program == 0) {
		textProgram.vertex_shader = reinterpret_cast<const char*>(tex_vertex);
		textProgram.fragment_shader = reinterpret_cast<const char*>(tex_fragment);

		GLuint vert = compile_shader(GL_VERTEX_SHADER, textProgram.vertex_shader);
		GLuint frag = compile_shader(GL_FRAGMENT_SHADER, textProgram.fragment_shader);

		textProgram.program = glCreateProgram();

		glAttachShader(textProgram.program, vert);
		glAttachShader(textProgram.program, frag);
		glLinkProgram(textProgram.program);

        const GLubyte* version = glGetString(GL_VERSION);
        printf("OpenGL version: %s\n", version);

		textProgram.posLoc = glGetAttribLocation(textProgram.program, "pos");
		textProgram.texCoordLoc = glGetAttribLocation(textProgram.program, "texCoord");
		textProgram.texLoc = glGetUniformLocation(textProgram.program, "font_tex");
		textProgram.colorLoc = glGetUniformLocation(textProgram.program, "color");
        sx = 0.42f/width;
        sy = -0.65f/height;

		loadFont();
		loadAtlas();
        std::cout << "Carregando textos estáticos do HUD..." << std::endl;
	}

    // === Desenho da câmera ===
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(program);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glEnableVertexAttribArray(positionLoc);
    glVertexAttribPointer(positionLoc, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), (void*)0);

    glEnableVertexAttribArray(texCoordLoc);
    glVertexAttribPointer(texCoordLoc, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), (void*)(2 * sizeof(GLfloat)));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(textureLoc, 0);

    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    glDisableVertexAttribArray(positionLoc);
    glDisableVertexAttribArray(texCoordLoc);

	glBindBuffer(GL_ARRAY_BUFFER, 0);

    static HudData hud_data = {};

    socketConnection.readHudData(hud_data);

    float time = std::chrono::duration<float>(std::chrono::steady_clock::now().time_since_epoch()).count();

	float roll = sin(time*pi/10)*35/180*pi;
	
	float pitch = sin(time*pi/10)*15;

	float compass = sin(time*pi/15)*pi;

    float arspd = 12+sin(time*pi/20)*2;
    
    std::cout << hud_data.roll*pi/180 << std::endl;
    std::cout << hud_data.roll << std::endl;

	/* =============================== Roll Indicator =============================== */
    drawRollIndicator(hud_data.roll*pi/180, aspect, rollIndicatorVBO, -RollIndicatorRadiusCenter);
	// /* =============================== Compass Indicator =============================== */
	drawCompassIndicator(hud_data.yaw*pi/180, aspect, compassIndicatorVBO, CompassIndicatorLines, -CompassIndicatorRadiusCenter);
	// /* =============================== Pitch Ladder =============================== */
	drawPitchIndicator(hud_data.pitch, hud_data.roll*pi/180, aspect, pitchLadderVBO, 0.0f);
    // /* =============================== W Central =============================== */
	drawWCenterLines(aspect);

    // /* =============================== Textos =============================== */
    


	// Exemplo: desenhar "Charlie" rotacionado em 45 graus no centro da tela
    float x = 0.0f; // posição X (NDC)
    float y = 0.0f; // posição Y (NDC)
    int center = 0; // centralizar
	uint8_t color_text[3] = {0, 1, 0}; // Cor verde

    draw_text("CAS", aspect, -1.05*aspect, -(0.2), sx, sy, true, 0, 0, 0, color_text);
    char str[16];
    snprintf(str, sizeof(str), "%.1f [m/s]", arspd);
    draw_text(str, aspect, -1.05*aspect, -(0.16), sx, sy, true, 0, 0, 0, color_text);
	draw_text("Altitude", aspect, 1.05*aspect, -(0.2), sx, sy, true, 0, 0, 0, color_text);

    snprintf(str, sizeof(str), "%d [m]", int(arspd) + 800);
    draw_text(str, aspect, 1.05*aspect, -(0.16), sx, sy, true, 0, 0, 0, color_text);
    // Alterna o check a cada 0.7 segundos
    static auto last_toggle = std::chrono::steady_clock::now();
    static bool show_check = false;
    if (!hud_data.alijamento) {
        show_check = true;
        draw_text("Status: ATT", aspect, -1.2*aspect, -(-0.2), sx, sy, false, 0, 0, 0, color_text);
    } else {
        auto now_toggle = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now_toggle - last_toggle).count() > 700) {
            show_check = !show_check;
            last_toggle = now_toggle;
        }
        if (show_check) {
            draw_text("Status: Alijado", aspect, -1.2*aspect, -(-0.2), sx, sy, false, 0, 0, 0, color_text);
        }  // Obtém o horário atual do sistema e exibe no HUD
    }
    
    auto now_time = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now_time);
    std::tm* now_tm = std::localtime(&now_c);
    char time_str[16];
    std::strftime(time_str, sizeof(time_str), "%H:%M:%S", now_tm);
    draw_text(time_str, aspect, -1.0*aspect, -0.8, sx, sy, true, 0, 0, 0, color_text);
	// draw_text("1.1 G", aspect, -0.9, -(-0.02), sx, sy, 0, 0, color);
	// int roll_deg = static_cast<int>(std::round(-roll * 180 / pi));
	// draw_text(std::to_string(roll_deg).c_str(), aspect, 0-0.01, -(0.7), sx, sy, 0, 0, color);

	drawTriangleRoll(aspect, hud_data.roll);
    static auto fps_last_time = std::chrono::steady_clock::now();
    static int fps_frame_count = 0;

    fps_frame_count++;
    auto fps_now = std::chrono::steady_clock::now();
    auto fps_elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(fps_now - fps_last_time).count();

    if (fps_elapsed >= 1) {
        float fps = fps_frame_count / (fps_elapsed / 1000.0f);
        std::cout << "FPS atual: " << fps << std::endl;
        fps_frame_count = 0;
        fps_last_time = fps_now;
    }
    return true;
}


