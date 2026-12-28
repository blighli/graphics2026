#version 120
varying vec3 P,N;
varying vec4 paint;
void main(){
 P=(gl_ModelViewMatrix*gl_Vertex).xyz;
 N=normalize(gl_NormalMatrix*gl_Normal);
 paint=gl_Color;
 gl_Position=gl_ProjectionMatrix*vec4(P,1.);
}
