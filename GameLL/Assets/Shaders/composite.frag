uniform sampler2D texture;
uniform vec2  resolution;
uniform float time;

// Phase 1
uniform float vignetteStrength;
uniform float grainStrength;

// Phase 2
uniform float aberrationStrength; // 0 = выкл, ~0.002-0.006 заметно
uniform float scanlineStrength;   // 0 = выкл, ~0.1-0.25 заметно
uniform vec3  lift;               // тени,   нейтраль (0,0,0)
uniform vec3  gamma;              // полутона, нейтраль (1,1,1)
uniform vec3  gain;               // света,  нейтраль (1,1,1)
uniform float saturation;         // 1 = original colours, 0 = greyscale
uniform vec3  tint;               // multiplied in after desaturation, neutral (1,1,1)
uniform float redKeep;            // 0..1: how much strong reds keep their colour when desaturated
uniform float dither;             // 0 = off, 1 = ordered dithering to 'levels' steps per channel
uniform float levels;             // colour steps per channel when dithering
uniform float curvature;          // 0 = flat, ~0.05 a gentle CRT bulge
uniform float pixelSize;          // screen pixels per scene pixel (dither follows the scene's pixel grid)

// 4x4 Bayer matrix, 0..1
float bayer(vec2 p) {
    int x = int(mod(p.x, 4.0));
    int y = int(mod(p.y, 4.0));
    int index = x + y * 4;
    float m[16];
    m[0] = 0.0;  m[1] = 8.0;  m[2] = 2.0;  m[3] = 10.0;
    m[4] = 12.0; m[5] = 4.0;  m[6] = 14.0; m[7] = 6.0;
    m[8] = 3.0;  m[9] = 11.0; m[10] = 1.0; m[11] = 9.0;
    m[12] = 15.0; m[13] = 7.0; m[14] = 13.0; m[15] = 5.0;
    for (int i = 0; i < 16; ++i) {
        if (i == index) { return (m[i] + 0.5) / 16.0; }
    }
    return 0.5;
}

float rand(vec2 co) {
    return fract(sin(dot(co, vec2(12.9898, 78.233))) * 43758.5453 + time);
}

void main() {
    vec2 uv = gl_TexCoord[0].xy;

    // CRT bulge: push the picture outwards from the centre; outside the tube is black.
    if (curvature > 0.0) {
        vec2 c = uv - vec2(0.5);
        c *= 1.0 + curvature * dot(c, c) * 4.0;
        c /= 1.0 + curvature;
        uv = c + vec2(0.5);
        if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) {
            gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0) * gl_Color;
            return;
        }
    }

    // хроматическая аберрация: R и B расходятся от центра, G остаётся на месте
    vec2 dir = uv - vec2(0.5);
    vec2 offset = dir * aberrationStrength;
    float r = texture2D(texture, uv - offset).r;
    float g = texture2D(texture, uv).g;
    float b = texture2D(texture, uv + offset).b;
    vec4 color = vec4(r, g, b, 1.0);

    // desaturate and tint toward the security-camera look of the main menu
    float luma = dot(color.rgb, vec3(0.299, 0.587, 0.114));
    // Strong reds (blood, warning lights) can keep their colour in a cold, grey world.
    float redness = smoothstep(0.06, 0.28, color.r - max(color.g, color.b));
    float keep = mix(saturation, 1.0, redness * redKeep);
    color.rgb = mix(vec3(luma), color.rgb, keep) * mix(tint, vec3(1.0), redness * redKeep);

    // цветокоррекция: тени -> полутона -> света
    color.rgb = color.rgb + lift * (1.0 - color.rgb);
    color.rgb = pow(max(color.rgb, 0.0), 1.0 / gamma);
    color.rgb = color.rgb * gain;

    // виньетка (с поправкой на аспект)
    vec2 pos = uv - vec2(0.5);
    pos.x *= resolution.x / resolution.y;
    float vig = 1.0 - dot(pos, pos) * vignetteStrength;
    color.rgb *= clamp(vig, 0.0, 1.0);

    // сканлайны
    float scan = 0.5 + 0.5 * sin(uv.y * resolution.y * 3.14159265);
    color.rgb *= mix(1.0, scan, scanlineStrength);

    // ordered dithering on the scene's own pixel grid
    if (dither > 0.0) {
        float threshold = bayer(floor(gl_FragCoord.xy / max(pixelSize, 1.0))) - 0.5;
        vec3 stepped = floor(color.rgb * levels + 0.5 + threshold) / levels;
        color.rgb = mix(color.rgb, stepped, dither);
    }

    // зерно
    float grain = rand(uv * resolution) - 0.5;
    color.rgb += grain * grainStrength;

    gl_FragColor = color * gl_Color;
}