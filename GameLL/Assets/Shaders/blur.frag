uniform sampler2D texture;
uniform vec2 direction; // (1/width, 0) для H, (0, 1/height) для V

void main() {
    vec2 uv = gl_TexCoord[0].xy;
    // Linear filtering combines taps (1,2) and (3,4) of the original
    // nine-tap kernel. The input textures must use GL_LINEAR.
    vec2 a = direction * 1.3846153846;
    vec2 b = direction * 3.2307692308;
    vec4 sum = texture2D(texture, uv) * 0.2270270270;
    sum += (texture2D(texture, uv-a) + texture2D(texture, uv+a)) * 0.3162162162;
    sum += (texture2D(texture, uv-b) + texture2D(texture, uv+b)) * 0.0702702703;
    gl_FragColor = sum * gl_Color;
}
