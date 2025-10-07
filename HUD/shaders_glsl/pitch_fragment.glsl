precision mediump float;
uniform float width;
uniform float height;
uniform float espaco;
uniform float linha_espessura;
uniform float tam_linha_central;
uniform float tam_linha_normal;
uniform float max_pitch;
varying vec2 uv;

// Função para máscara das linhas do pitch ladder
float pitch_ladder_mask(float deslocamento, float espaco, float linha_espessura, float tam_linha_central, float tam_linha_normal, float max_pitch, float centro_vazio) {
    vec2 center = uv - vec2(0.5, 0.5);
    float mask_linhas = 0.0;
    for (float i = -max_pitch; i <= max_pitch; i += 1.0) {
        float linha_y = i * espaco + deslocamento;
        float dist_linha = abs(center.y - linha_y);
        float tam_linha = mix(tam_linha_normal, tam_linha_central, step(abs(i), 0.5));
        float centro_vazio_mask = step(centro_vazio, abs(center.x));
        float linha_esq = step(-tam_linha, center.x) * step(center.x, -centro_vazio);
        float linha_dir = step(centro_vazio, center.x) * step(center.x, tam_linha);
        float linha_mask = (linha_esq + linha_dir) * step(dist_linha, linha_espessura) * centro_vazio_mask;
        mask_linhas += linha_mask;
        // Marcadores verticais nas secundárias
        float altura_marcador = espaco * 0.1;
        float largura_marcador = linha_espessura;
        float marcador_esq = step(-tam_linha - largura_marcador, center.x) * step(center.x, -tam_linha + largura_marcador);
        float marcador_dir = step(tam_linha - largura_marcador, center.x) * step(center.x, tam_linha + largura_marcador);
        if (i > 0.1) {
            marcador_esq = marcador_esq * step(linha_y, center.y) * step(center.y, linha_y + altura_marcador);
            marcador_dir = marcador_dir * step(linha_y, center.y) * step(center.y, linha_y + altura_marcador);
        }
        if (i < -0.1) {
            marcador_esq = marcador_esq * step(center.y, linha_y) * step(linha_y - altura_marcador, center.y);
            marcador_dir = marcador_dir * step(center.y, linha_y) * step(linha_y - altura_marcador, center.y);
        }
        mask_linhas += (marcador_esq + marcador_dir) * centro_vazio_mask;
    }
    return mask_linhas;
}

void main() {
    vec2 center = uv - vec2(0.5, 0.5);
    center.x *= width / height;
    float centro_vazio = 0.04;
    float deslocamento = 0.0;
    float mask_linhas = pitch_ladder_mask(deslocamento, espaco, linha_espessura, tam_linha_central, tam_linha_normal, max_pitch, centro_vazio);
    float a = step(0.5, mask_linhas);;
    gl_FragColor = vec4(0.0, a, 0.0, a);
}