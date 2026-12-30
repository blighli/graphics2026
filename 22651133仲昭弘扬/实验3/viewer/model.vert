#version 120
varying vec3 p, normal, eye, albedo;
varying vec4 finish;
uniform int pass;

void main() {
    p = gl_Vertex.xyz;
    normal = gl_Normal;
    eye = gl_ModelViewMatrixInverse[3].xyz;
    albedo = gl_Color.rgb;
    finish = gl_MultiTexCoord0;
    if (pass == 2)
        p -= vec3(-0.6, 0.88, 0.62) * ((p.y + 1.493) / 0.88);
    gl_Position = gl_ModelViewProjectionMatrix * vec4(p, 1.0);
}
