#version 120
varying vec2 local;
uniform vec2 coneCos;
void main() {
    float r = length(local);
    float falloff = max(0.0, 1.0 - r);
    if (coneCos.x > -1.5 && r > 0.00001)
        falloff *= smoothstep(coneCos.x, coneCos.y, local.x / r);
    // Previous renderer submitted every lamp twice. Preserve that exposure
    // in one additive pass. Alpha already includes optical transmission.
    gl_FragColor = vec4(gl_Color.rgb * (2.0 * gl_Color.a * falloff), 1.0);
}
