#version 100
precision mediump float;
uniform sampler2D font_tex;
uniform vec3 color;
varying vec2 uv;
void main() {
    float a = texture2D(font_tex, uv).a;
    gl_FragColor = vec4(color, a);
}