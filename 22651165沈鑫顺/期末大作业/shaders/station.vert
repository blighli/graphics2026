#version 120
uniform bool sky;
uniform vec3 field;
varying vec3 point, eye, normal, diffuse, emission;
varying float gloss, solar;
void main() {
    if (sky) {
        gl_Position = gl_Vertex;
        point = mat3(gl_ModelViewMatrixInverse) * vec3((gl_Vertex.xy + vec2(.17, -.09)) * field.xy, -1.0);
    } else {
        vec4 view = gl_ModelViewMatrix * gl_Vertex;
        gl_Position = gl_ProjectionMatrix * view;
        eye = view.xyz;
        normal = gl_NormalMatrix * gl_Normal;
        point = gl_Vertex.xyz;
        diffuse = gl_Color.rgb;
        emission = gl_MultiTexCoord0.rgb;
        gloss = gl_MultiTexCoord0.w;
        solar = gl_Color.a;
    }
}
