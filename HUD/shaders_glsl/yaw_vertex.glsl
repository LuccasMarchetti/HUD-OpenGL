attribute vec2 pos;
varying vec2 uv;

void main() {
    uv = (pos + 1.0) * 0.5; // converte de NDC [-1,1] para [0,1]
    gl_Position = vec4(pos, 0.0, 1.0);
}