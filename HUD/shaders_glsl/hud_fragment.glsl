precision mediump float;
uniform float width;
uniform float height;
uniform float tempo;
uniform float espessura;
uniform float arco;
uniform float espaco;
uniform float linha_espessura;
uniform float tam_linha_central;
uniform float tam_linha_normal;
uniform float max_pitch;
uniform vec3 cor_arco;
uniform vec3 cor_linhas;
varying vec2 uv;
uniform sampler2D video_tex;


// Função para marcadores radiais do roll indicator
float roll_markers_mask(vec2 rot_center, float raio, float aspect) {
    float mask = 0.0;
    float marcadores[11];
    marcadores[0]=0.0; marcadores[1]=10.0; marcadores[2]=20.0; marcadores[3]=30.0; marcadores[4]=45.0; marcadores[5]=60.0;
    marcadores[6]=-10.0; marcadores[7]=-20.0; marcadores[8]=-30.0; marcadores[9]=-45.0; marcadores[10]=-60.0;
    for(int i=0; i<10; i++) {
    float ang = (90.0 + marcadores[i]) * 3.1415926 / 180.0;
    float x_dir = cos(ang) * raio / aspect;
    float y_dir = sin(ang) * raio;
    float x_in = cos(ang) * (raio-0.012) / aspect;
    float y_in = sin(ang) * (raio-0.012);
    vec2 p = rot_center;
    vec2 a = vec2(x_in, y_in);
    vec2 b = vec2(x_dir, y_dir);
    vec2 ab = b - a;
    float t = clamp(dot(p - a, ab) / dot(ab, ab), 0.0, 1.0);
    vec2 proj = a + t * ab;
    float dist = length(p - proj);
    float largura = 0.0008;
    float linha = step(dist, largura);
    mask += linha;
    }
    return clamp(mask, 0.0, 1.0);
}

// Função para máscara do arco semicircular
float arco_mask(vec2 rot_center, float raio, float espessura, float arco) {
    float ponto_angulo = atan(rot_center.y, rot_center.x);
    ponto_angulo = mod(ponto_angulo + 2.0 * 3.1415926, 2.0 * 3.1415926);
    float arco_inicio = 3.1415926/2.0 - arco/2.0;
    float arco_fim = 3.1415926/2.0 + arco/2.0;
    float dentro_arco = step(arco_inicio, ponto_angulo) * step(ponto_angulo, arco_fim);
    float dist = length(rot_center);
    float borda = step(raio - espessura, dist) * step(dist, raio + espessura);
    return borda * dentro_arco;
    vec4 video_color = texture2D(video_tex, uv);
    return 0.0;
}

// Função para máscara das linhas do pitch ladder
float pitch_ladder_mask(vec2 rot_center, float deslocamento, float espaco, float linha_espessura, float tam_linha_central, float tam_linha_normal, float max_pitch, float centro_vazio, float lado_quad) {
    float mask_linhas = 0.0;
    float mask_quadrado = step(abs(rot_center.x), lado_quad) * step(abs(rot_center.y), lado_quad);
    for (float i = -max_pitch; i <= max_pitch; i += 1.0) {
    float linha_y = i * espaco + deslocamento;
    float dist_linha = abs(rot_center.y - linha_y);
    float tam_linha = mix(tam_linha_normal, tam_linha_central, step(abs(i), 0.5));
    float centro_vazio_mask = step(centro_vazio, abs(rot_center.x));
    float linha_esq = step(-tam_linha, rot_center.x) * step(rot_center.x, -centro_vazio);
    float linha_dir = step(centro_vazio, rot_center.x) * step(rot_center.x, tam_linha);
    float linha_mask = (linha_esq + linha_dir) * step(dist_linha, linha_espessura) * centro_vazio_mask * mask_quadrado;
    mask_linhas += linha_mask;
    // Marcadores verticais nas secundárias
    if (i > 0.1) {
        float altura_marcador = espaco * 0.1;
        float largura_marcador = linha_espessura;
        float marcador_esq = step(-tam_linha - largura_marcador, rot_center.x) * step(rot_center.x, -tam_linha + largura_marcador)
        * step(linha_y, rot_center.y) * step(rot_center.y, linha_y + altura_marcador);
        float marcador_dir = step(tam_linha - largura_marcador, rot_center.x) * step(rot_center.x, tam_linha + largura_marcador)
        * step(linha_y, rot_center.y) * step(rot_center.y, linha_y + altura_marcador);
//       marcador_esq += step(-tam_linha - largura_marcador, rot_center.x) * step(rot_center.x, -tam_linha + largura_marcador)
//         * step(rot_center.y, linha_y) * step(linha_y - altura_marcador, rot_center.y);
//       marcador_dir += step(tam_linha - largura_marcador, rot_center.x) * step(rot_center.x, tam_linha + largura_marcador)
//         * step(rot_center.y, linha_y) * step(linha_y - altura_marcador, rot_center.y);
        mask_linhas += (marcador_esq + marcador_dir) * centro_vazio_mask * mask_quadrado;
    }
    if (i < -0.1) {
        float altura_marcador = espaco * 0.1;
        float largura_marcador = linha_espessura;
//       float marcador_esq = step(-tam_linha - largura_marcador, rot_center.x) * step(rot_center.x, -tam_linha + largura_marcador)
//         * step(linha_y, rot_center.y) * step(rot_center.y, linha_y + altura_marcador);
//       float marcador_dir = step(tam_linha - largura_marcador, rot_center.x) * step(rot_center.x, tam_linha + largura_marcador)
//         * step(linha_y, rot_center.y) * step(rot_center.y, linha_y + altura_marcador);
        float marcador_esq = step(-tam_linha - largura_marcador, rot_center.x) * step(rot_center.x, -tam_linha + largura_marcador)
        * step(rot_center.y, linha_y) * step(linha_y - altura_marcador, rot_center.y);
        float marcador_dir = step(tam_linha - largura_marcador, rot_center.x) * step(rot_center.x, tam_linha + largura_marcador)
        * step(rot_center.y, linha_y) * step(linha_y - altura_marcador, rot_center.y);
        mask_linhas += (marcador_esq + marcador_dir) * centro_vazio_mask * mask_quadrado;
    }
    }
    return mask_linhas;
}

// Função para máscara da bússola 2D
float compass_mask(vec2 center, float compass_y, float compass_linha_longa, float compass_linha_curta, float compass_espessura, float compass_pitch) {
    float mask_compass = 0.0;
    float compass_step = 5.0;
// Pegar o piso de compass_pitch para evitar problemas com valores negativos
    float compass_pitch_step_floor = floor(compass_pitch/compass_step);
    for (float i = -25.0; i <= 25.0; i += compass_step) {
    float ang = mod(compass_pitch_step_floor * compass_step + i, 360.0);
    float x = (i + compass_pitch_step_floor * compass_step - compass_pitch) / 25.0;
    float faixa_x = x * 1.0;
    float dist_x = abs(center.x - faixa_x);
    float dist_y = abs(center.y - compass_y);
    float barra_longa = step(0.0, 0.5 - abs(mod(ang, 15.0)));
    float linha_altura = compass_linha_curta + barra_longa * (compass_linha_longa - compass_linha_curta);
    float linha_mask = step(dist_x, compass_espessura) * step(dist_y, linha_altura);
    mask_compass += linha_mask;
    }
    return mask_compass;
}

void main() {
    vec4 video_color = texture2D(video_tex, uv);
    // float alpha = 0.7;
    // vec2 center = uv - vec2(0.5, 0.5);
    // center.x *= width / height;
    // float angulo = tempo;
    // float cosA = cos(angulo);
    // float sinA = sin(angulo);
    // vec2 rot_center = vec2(center.x * cosA - center.y * sinA, center.x * sinA + center.y * cosA);
    // float raio = 0.3;
    // float centro_vazio = 0.04;
    // float lado_quad = raio * 0.7;
    // float aspect = 1.0;
    // float mask_roll_markers = roll_markers_mask(rot_center, raio, aspect);

    // float mask_arco = arco_mask(rot_center, raio, espessura, arco);
    // float deslocamento = sin(tempo) * 0.3;
    // float mask_linhas = pitch_ladder_mask(rot_center, deslocamento, espaco, linha_espessura, tam_linha_central, tam_linha_normal, max_pitch, centro_vazio, lado_quad);
    // float compass_y = 0.46;
    // float compass_linha_longa = 0.08;
    // float compass_linha_curta = 0.045;
    // float compass_espessura = 0.002;
    // float compass_pitch = mod(sin(tempo/20.0)  * 300.0, 360.0);
    // float mask_compass = compass_mask(center, compass_y, compass_linha_longa, compass_linha_curta, compass_espessura, compass_pitch);

    // vec4 overlay_arco = vec4(cor_arco, alpha * mask_arco);
    // vec4 overlay_linhas = vec4(cor_linhas, alpha * clamp(mask_linhas, 0.0, 1.0));
    // vec4 base = video_color;
    // vec4 cor = mix(base, overlay_arco, overlay_arco.a);
    // cor = mix(cor, overlay_linhas, overlay_linhas.a);
    // vec4 compass_color = vec4(1.0, 1.0, 1.0, alpha * clamp(mask_compass, 0.0, 1.0));
    // cor = mix(cor, compass_color, compass_color.a);
    // vec4 roll_marker_color = vec4(1.0, 0.0, 0.0, alpha * mask_roll_markers);
    // cor = mix(cor, roll_marker_color, roll_marker_color.a);
    gl_FragColor = video_color;
    }