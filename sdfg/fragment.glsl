#version 410 core
uniform float time;
out vec4 myColor;
void main() {
    float r = (sin(time) + 1.0) / 2.0;
    float g = (cos(time * 0.7) + 1.0) / 2.0;
    float b = (sin(time * 1.3) + 1.0) / 2.0;
    myColor = vec4(r, g, b, 1.0);
}