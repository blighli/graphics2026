#version 120
varying vec3 n;
varying vec3 world;
varying vec3 local;
varying vec4 paint;
uniform float flex;
void main()
{
    // 飞行时羽尖的行程稍滞后于肩轴。弯曲后同步修正法线。
    vec4 v = gl_Vertex;
    float reach = max(0., -v.y - 41.);
    v.z += flex * reach * reach;
    vec3 normal = gl_Normal;
    normal.y += 2. * flex * reach * normal.z;
    vec4 p = gl_ModelViewMatrix * v;
    world = p.xyz;
    local = gl_Vertex.xyz;
    n = normalize(gl_NormalMatrix * normal);
    paint = gl_Color;
    gl_Position = gl_ProjectionMatrix * p;
}
