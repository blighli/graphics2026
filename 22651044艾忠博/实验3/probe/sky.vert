#version 120
uniform vec3 forward, right, up;
varying vec3 ray;

void main() {
    ray = forward + right * gl_Vertex.x + up * gl_Vertex.y;
    gl_Position = gl_Vertex;
}
