#version 440
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float time;
    float mode;
    float load;
};

float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x),
               mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}
float fbm(vec2 p) {
    float a = 0.5, s = 0.0;
    for (int i = 0; i < 6; i++) { s += a * noise(p); p = p * 2.03 + vec2(1.7, 9.2); a *= 0.5; }
    return s;
}
float terrainH(vec2 p) { return 3.0 * fbm(p * 0.25); }

vec3 sceneLandscape(vec2 uv) {
    vec3 ro = vec3(0.0, 4.5, time * 2.0);
    vec3 rd = normalize(vec3(uv, 1.3));
    vec3 col = vec3(0.45, 0.65, 0.95) - rd.y * 0.4;
    float t = 0.5;
    int steps = int(90.0 * load);
    for (int i = 0; i < 512; i++) {
        if (i >= steps) break;
        vec3 p = ro + rd * t;
        float h = p.y - terrainH(p.xz);
        if (h < 0.01 * t) {
            vec2 e = vec2(0.02, 0.0);
            vec3 n = normalize(vec3(terrainH(p.xz - e.xy) - terrainH(p.xz + e.xy), 2.0 * e.x,
                                    terrainH(p.xz - e.yx) - terrainH(p.xz + e.yx)));
            float dif = clamp(dot(n, normalize(vec3(0.6, 0.7, -0.3))), 0.0, 1.0);
            vec3 base = mix(vec3(0.25, 0.45, 0.18), vec3(0.6, 0.55, 0.5), smoothstep(1.2, 2.6, p.y));
            col = base * (0.2 + dif);
            col = mix(col, vec3(0.6, 0.7, 0.85), 1.0 - exp(-0.012 * t));
            break;
        }
        t += max(0.02, h * 0.5);
        if (t > 80.0) break;
    }
    return col;
}

vec3 sceneSpheres(vec2 uv) {
    vec3 ro = vec3(sin(time * 0.4) * 2.0, 1.0 + cos(time * 0.3), time * 1.5);
    vec3 rd = normalize(vec3(uv, 1.4));
    vec3 col = vec3(0.02, 0.03, 0.06);
    float t = 0.0, glow = 0.0;
    int steps = int(110.0 * load);
    for (int i = 0; i < 512; i++) {
        if (i >= steps) break;
        vec3 p = ro + rd * t;
        vec3 q = mod(p + 2.0, 4.0) - 2.0;
        float d = length(q) - 0.8 + 0.12 * sin(5.0 * p.x + time) * sin(5.0 * p.y) * sin(5.0 * p.z);
        glow += 0.02 / (0.2 + abs(d));
        if (d < 0.005) {
            vec3 n = normalize(q);
            float dif = clamp(dot(n, normalize(vec3(0.5, 0.8, -0.4))), 0.0, 1.0);
            col = vec3(0.9, 0.5, 0.15) * (0.15 + dif) + 0.3 * pow(1.0 - clamp(dot(n, -rd), 0.0, 1.0), 3.0);
            break;
        }
        t += d * 0.8;
        if (t > 60.0) break;
    }
    return col + vec3(0.1, 0.2, 0.4) * glow * 0.05;
}

void main() {
    vec2 uv = (qt_TexCoord0 * 2.0 - 1.0) * vec2(1.7778, -1.0);
    vec3 c = (mode < 0.5) ? sceneLandscape(uv) : sceneSpheres(uv);
    fragColor = vec4(pow(clamp(c, 0.0, 1.0), vec3(0.45)), 1.0) * qt_Opacity;
}
