#version 330 core
in vec2 uv;
out vec4 color;
uniform sampler2D scene, depth;
void main(){
    vec2 p=uv*.5+.5;
    vec2 dx=vec2(1./textureSize(scene,0).x,0),dy=vec2(0,1./textureSize(scene,0).y);
    vec3 c=texture(scene,p).rgb;
    float z=1.-texture(depth,p).r;
    float neighbor=max(max(texture(depth,p-dx).r,texture(depth,p+dx).r),
                       max(texture(depth,p-dy).r,texture(depth,p+dy).r));
    float edge=smoothstep(.019,.086,(neighbor-1.+z)/max(.0003,z));
    // 用相邻像素的颜色差平滑细线，保留色块内部的清晰边界。
    vec3 l=texture(scene,p-dx).rgb, r=texture(scene,p+dx).rgb;
    vec3 t=texture(scene,p+dy).rgb, b=texture(scene,p-dy).rgb;
    vec3 weights=vec3(.299,.587,.114);
    vec2 tangent=vec2(dot(t-b,weights),dot(l-r,weights));
    float amount=length(tangent);
    vec2 stride=(dx+dy)*tangent/(.025+amount)*.65;
    vec3 smoothColor=(texture(scene,p+stride).rgb+texture(scene,p-stride).rgb)*.5;
    c=mix(c,smoothColor,smoothstep(.06,.25,amount)*.84);
    color=vec4(mix(c,c*.24+vec3(.044,.052,.076),edge*.66),1.);
}
