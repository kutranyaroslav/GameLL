#version 120
varying vec2 local;
void main() {
    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
    gl_FrontColor = gl_Color;
    local = gl_MultiTexCoord0.xy;
}
