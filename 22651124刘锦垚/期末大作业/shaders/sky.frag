#version 330 core
in vec2 uv;
out vec4 pixel;
uniform vec3 right,up,forward,sun;
uniform float night,time;

float hash(vec2 p) {
    vec3 p3=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));
    p3+=dot(p3,p3.yzx+33.33);
    return fract((p3.x+p3.y)*p3.z);
}
void main() {
    vec2 q=uv*2.-1.;
    vec3 d=normalize(forward+right*q.x+up*q.y);
    float late=smoothstep(0.,.52,night),dark=smoothstep(.52,1.,night);
    float k=max(0.,d.y);
    float f=pow(clamp(k*1.65,0.,1.),.59);
    vec3 horizon=mix(mix(vec3(1.,.94,.786),vec3(1.,.713,.413),late),vec3(.281,.428,.574),dark);
    vec3 top=mix(mix(vec3(.195,.676,.864),vec3(.595,.477,.675),late),vec3(.031,.078,.199),dark);
    vec3 col=mix(horizon,top,f);
    float dist=length(d-sun);
    col+=mix(vec3(.47,.27,.07),vec3(.135,.216,.29),dark)*exp(-dist*4.);
    col=mix(col,mix(vec3(1.,1.,.867),vec3(.955,.978,1.),dark),1.-smoothstep(.045,.049,dist));
    if(dark>.02 && k>.015) {
        vec2 coord=d.xz/(.71+k)*189.;
        float seed=hash(floor(coord));
        float twinkle=.77+.18*sin(time*1.7+seed*199.);
        float star=(1.-smoothstep(0.,.155, length(fract(coord)-.5)))*step(.959,seed);
        col+=star*twinkle*dark*smoothstep(.02,.35,k);
    }
    pixel=vec4(col,1.);
}
