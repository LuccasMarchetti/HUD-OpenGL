#version 100
attribute vec2 pos;
attribute vec2 texCoord;
varying vec2 uv;

uniform vec2 center; // centro de rotação
uniform float rot;   // ângulo em radianos
uniform float aspect;

void main() {
    // Translada para origem
    vec2 p = pos - center;
    p.x /= aspect;
    // Rotaciona
    float c = cos(rot);
    float s = sin(rot);
    vec2 pr = vec2(
        p.x * c - p.y * s,
        p.x * s + p.y * c
    );
    pr.x *= aspect;
    // Volta para o centro
    pr += center;

    gl_Position = vec4(pr, 0.0, 1.0);
    uv = texCoord;
}