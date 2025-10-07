precision mediump float;
uniform float width;
uniform float global_height;
uniform float espessura;
uniform float max_pitch;
varying vec2 uv;

// Função para máscara da bússola 2D
float yaw_mask(vec2 center, float yaw_y, float yaw_linha_longa, float yaw_linha_curta, float yaw_espessura, float yaw_pitch) {
    float mask_yaw = 0.0;
    float yaw_step = 5.0;
    float yaw_pitch_step_floor = floor(yaw_pitch/yaw_step);
    for (float i = -5.0; i <= 5.0; i += yaw_step) {
        float ang = mod(yaw_pitch_step_floor * yaw_step + i, 360.0);
        float x = (i + yaw_pitch_step_floor * yaw_step - yaw_pitch) / 5.0;
        float faixa_x = x * 1.0;
        float dist_x = abs(center.x - faixa_x);
        float dist_y = abs(center.y - yaw_y);
        float barra_longa = step(0.0, 0.5 - abs(mod(ang, 15.0)));
        float linha_altura = yaw_linha_curta + barra_longa * (yaw_linha_longa - yaw_linha_curta);
        float linha_mask = step(dist_x, yaw_espessura) * step(dist_y, linha_altura);
        mask_yaw += linha_mask;
    }
    return mask_yaw;
}

void main() {
    // Normaliza para [-1, 1] no eixo x, independente da largura
    vec2 center = vec2(
        (uv.x - 0.5) * (width / global_height) * 2.0,
        uv.y - 0.5
    );
    
    float yaw_y = 0.46;
    float yaw_linha_longa = 0.7;
    float yaw_linha_curta = 0.35;
    float yaw_espessura = 0.2;
    float yaw_pitch = 0.0;
    float mask_yaw = yaw_mask(center, yaw_y, yaw_linha_longa, yaw_linha_curta, yaw_espessura, yaw_pitch);

    float a = step(0.5, mask_yaw); // 0.5 é o limiar, ajuste se necessário
    gl_FragColor = vec4(a, 0.0, 0.0, a);
}