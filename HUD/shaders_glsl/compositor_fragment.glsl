precision mediump float;
uniform sampler2D base_tex;
uniform sampler2D overlay_tex;
uniform float angle;
varying vec2 uv;

vec2 rotate(vec2 p, float angle, vec2 center) {
    float s = sin(angle), c = cos(angle);
    p -= center;
    p = mat2(c, -s, s, c) * p;
    return p + center;
}




void main() {
    vec2 box_min = vec2(1.0/4.0, 1.0/4.0);
    vec2 box_max = vec2(3.0/4.0, 3.0/4.0);
    vec2 box_center = (box_min + box_max) * 0.5;
    float angle_rad = angle * 3.14159 / 180.0;

    // Rotaciona o uv em torno do centro do quadrado ANTES do teste
    vec2 rotated_uv = rotate(uv, -angle_rad, box_center);

    vec4 base = vec4(0.0);

    // Agora o quadrado de exibição também gira!
    if (rotated_uv.x >= box_min.x && rotated_uv.x <= box_max.x &&
        rotated_uv.y >= box_min.y && rotated_uv.y <= box_max.y) {
        // Mapeia o quadrado rotacionado para o crop central da textura (sem esticar)
        vec2 local_uv = mix(box_min, box_max, (rotated_uv - box_min) / (box_max - box_min));
        base = texture2D(base_tex, local_uv);
    }

    vec4 overlay = texture2D(overlay_tex, uv);

    float out_a = overlay.a + base.a * (1.0 - overlay.a);
    vec3 out_rgb = (overlay.rgb * overlay.a + base.rgb * base.a * (1.0 - overlay.a)) / max(out_a, 1e-6);
    gl_FragColor = vec4(out_rgb, out_a);
}