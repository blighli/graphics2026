#version 120
uniform mat4 lightVP;
varying vec3 position, normal, shadowUV;

void main() {
    // The camera is in the projection stack. ModelView holds the part's rotation.
    vec4 world = gl_ModelViewMatrix * gl_Vertex;
    position = world.xyz;
    normal = gl_NormalMatrix * gl_Normal;
    shadowUV = 0.5 * (lightVP * world).xyz + 0.5;
    gl_Position = gl_ProjectionMatrix * world;
}
