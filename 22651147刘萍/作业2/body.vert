#version 120

varying vec3 eyePosition;
varying vec3 eyeNormal;
varying vec2 texCoord;

void main()
{
    vec4 position = gl_ModelViewMatrix * gl_Vertex;
    eyePosition = position.xyz;
    eyeNormal = normalize(gl_NormalMatrix * gl_Normal);
    texCoord = gl_MultiTexCoord0.xy;
    gl_Position = gl_ProjectionMatrix * position;
}
