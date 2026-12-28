Shader "Ocean/Surface" {
 SubShader {
  Tags { "RenderPipeline"="UniversalPipeline" "Queue"="Geometry" }
  Pass {
   Cull Off
   HLSLPROGRAM
   #pragma vertex vert
   #pragma fragment frag
   #pragma target 4.5
   #include "Optics.hlsl"
   #include "CloudLookup.hlsl"
   #include "RainWeather.hlsl"
   float4 _Motion;
   float4 _Water; // in-scattering, particle density, depth at z=0 (m), sand
   float3 _OceanWaterAbsorption;
   static const float DetailStart=32.0;
   static const float DetailEnd=108.0;
   struct Vary {
       float4 pos:SV_POSITION;
       float3 world:TEXCOORD0;
       float3 normalWS:TEXCOORD1;
       float2 baseXZ:TEXCOORD2;
       float crest:TEXCOORD3;
   };
   void wave(float2 x,float2 dir,float wavelength,float amp,
             inout float3 p,inout float3 dx,inout float3 dz) {
       dir=normalize(dir);
       float k=2*PI/wavelength;
       float phase=k*dot(dir,x)-sqrt(9.81*k)*_Motion.x;
       float s=sin(phase),c=cos(phase);
       float a=amp*_Motion.y*(1-smoothstep(8*wavelength,24*wavelength,x.y));
       p+=a*float3(dir.x*c,s,dir.y*c);
       float3 slope=k*a*float3(-dir.x*s,c,-dir.y*s);
       dx+=slope*dir.x;
       dz+=slope*dir.y;
   }
   // The two swells travel shoreward. Their crest lines bend as phase drifts
   // along the crest. Evaluate the same derivatives for normals and compression.
   void swell(float2 x,float2 dir,float lengthM,float height,float steepness,float offset,
              inout float3 p,inout float3 dx,inout float3 dz) {
       dir=normalize(dir);
       float2 crossWind=float2(-dir.y,dir.x);
       float k=2*PI/lengthM;
       float bend=dot(crossWind,x)*.32+offset;
       float phase=k*dot(dir,x)-sqrt(9.81*k)*_Motion.x+offset+.71*sin(bend);
       float2 phaseGrad=k*dir+.2272*cos(bend)*crossWind;
       float fade=1-smoothstep(54,130,x.y);
       float a=height*_Motion.y*fade;
       float s=sin(phase),c=cos(phase);
       float q=steepness/max(1,_Motion.y/.82);
       float3 shape=float3(q*dir.x*c,s+.28*(s*s-.5),q*dir.y*c);
       p+=a*shape;
       float3 slope=a*float3(-q*dir.x*s,c*(1+.56*s),-q*dir.y*s);
       dx+=slope*phaseGrad.x;
       dz+=slope*phaseGrad.y;
       float u=saturate((x.y-54)/76);
       dz-=shape*(height*_Motion.y*6*u*(1-u)/76);
   }
   float detailLevel(float distanceZ) {
       return 1-smoothstep(DetailStart,DetailEnd,distanceZ);
   }
   Vary vert(float3 p:POSITION) {
       Vary o;
       float3 basePosition=p;
       float3 dx=float3(1,0,0),dz=float3(0,0,1);
       float2 x=p.xz;
       float detail=detailLevel(x.y);
       [branch] if(detail>0) {
           swell(x,float2(.18,-1),9.1,.53,1.72,1.8,p,dx,dz);
           swell(x,float2(-.48,-1),6.2,.17,.92,4.4,p,dx,dz);
           wave(x,float2(.7,-.5),3.8,.064,p,dx,dz);
           wave(x,float2(-.1,-1),2.5,.027,p,dx,dz);
           wave(x,float2(-.75,-.55),1.6,.016,p,dx,dz);
           float3 displacement=p-basePosition;
           float u=saturate((x.y-DetailStart)/(DetailEnd-DetailStart));
           float fadeDerivative=-6*u*(1-u)/(DetailEnd-DetailStart);
           p=basePosition+detail*displacement;
           dx=lerp(float3(1,0,0),dx,detail);
           dz=lerp(float3(0,0,1),dz,detail)+fadeDerivative*displacement;
       }
       o.crest=1-(dx.x*dz.z-dx.z*dz.x);
       o.normalWS=normalize(cross(dz,dx));
       o.pos=TransformWorldToHClip(p);
       o.world=p;
       o.baseXZ=x;
       return o;
   }
   float smith(float n,float a2) {
       return 2*n/(n+sqrt(a2+(1-a2)*n*n));
   }
   float fresnelWater(float cosine) {
       return .0204+.9796*pow(1-saturate(cosine),5);
   }
   float3 waterScatterCoefficient() {
       return float3(.002,.008,.015)+float3(.024,.067,.084)*_Water.y;
   }
   float3 waterAmbient(float sunAltitude) {
       if(_OceanOvercast>.5)
           return cloudReflection(normalize(float3(0,.87,.49))).rgb*1.63;
       float dayGlow=smoothstep(-.1,.43,sunAltitude);
       float skyWeight=saturate(.79*_Optics.x+.21*_Optics.y);
       return _OceanSunTint*skyWeight*lerp(float3(.28,.29,.35),float3(1.48,1.94,2.18),dayGlow);
   }
   float3 compressSkyReflection(float3 sky) {
       return sky*.77/(1+.26*max(sky.r,max(sky.g,sky.b)));
   }
   float3 overcastWaterColor(float3 color,float viewUp) {
       float luma=dot(color,float3(.2126,.7152,.0722));
       float desaturation=.72*_OceanOvercast*smoothstep(.008,.14,viewUp);
       return lerp(color,luma*float3(.84,.97,1.10),desaturation);
   }
   float3 distantWater(float3 V,float3 L) {
       float viewUp=saturate(V.y);
       float3 reflectionDirection=float3(-V.x,viewUp,-V.z);
       float3 horizonSky=compositeClouds(skyLight(reflectionDirection),reflectionDirection,
                                        cloudReflection(reflectionDirection));
       float flatFresnel=fresnelWater(viewUp);
       float3 scattering=waterScatterCoefficient();
       // Deep water limit of the diffuse integral, using a representative
       // refraction angle. There is no resolved seabed or surface microfacet.
       float3 diffuse=waterAmbient(L.y)*scattering/(PI*(_OceanWaterAbsorption+scattering)*1.86);
       float3 color=(1-flatFresnel)*_Water.x*diffuse;
       color+=_Optics.z*flatFresnel*compressSkyReflection(horizonSky);
       if(_Optics.z>.5)
           color=lerp(color,horizonSky,1-smoothstep(0,.029,viewUp));
       return overcastWaterColor(color,viewUp);
   }
   // Animated caustic approximation evaluated at the refracted seabed hit.
   float caustic(float2 p,float t) {
       float2 q=p+float2(.28*sin(p.y*1.7+t),.34*sin(p.x*1.3-.7*t));
       float a=sin(4.1*q.x+.9*t)+sin(4.7*q.y-1.1*t)+.65*sin(dot(q,float2(3.2,-3.8))+.54*t);
       float b=sin(dot(q,float2(5.2,2.2))-.94*t)+cos(5.6*q.y+.72*t);
       return .90+.71*exp(-32*a*a)+.32*exp(-44*b*b);
   }
   // The shelf starts with a gentle slope. Its gradient increases smoothly
   // offshore instead of changing abruptly at the end of the shallows.
   float2 seabedDepthAndSlope(float z) {
       float offshore=max(0,z-6.5);
       float blend=offshore/(offshore+11);
       return float2(_Water.z+.055*z+.37*offshore*blend,
                     .055+.37*blend*(2-blend));
   }
   float seabedDistance(float3 world,float3 ray) {
       const float maxDistance=160;
       float down=-ray.y;
       float dist=clamp((world.y+_Water.z+.055*world.z)/max(.001,down-.055*ray.z),.05,maxDistance);
       [unroll] for(int step=0;step<5;step++) {
           float2 bed=seabedDepthAndSlope(world.z+ray.z*dist);
           float heightAboveBed=world.y-down*dist+bed.x;
           float slope=down-bed.y*ray.z;
           dist=clamp(dist+heightAboveBed/max(.04,slope),.05,maxDistance);
       }
       return dist;
   }
   // Single scattering in homogeneous water. Both paths use metres.
   float3 waterLight(float3 world,float3 V,float3 N,float3 L,float3 sun,float compression) {
       // Use a filtered normal for the transmission path. Fine capillary
       // normals still provide the full variation in the specular term.
       float3 transmissionNormal=normalize(lerp(float3(0,1,0),N,.80));
       float3 ray=refract(-V,transmissionNormal,1.0/1.333);
       // Sun enters at a displaced surface point, use the mean normal for irradiance.
       float3 beam=refract(-L,float3(0,1,0),1.0/1.333);
       float down=-ray.y;
       float sunDown=max(.18,-beam.y);
       float dist=seabedDistance(world,ray);
       float3 bed=world+ray*dist;
       float3 scatter=waterScatterCoefficient();
       float3 extinction=_OceanWaterAbsorption+scatter;
       float nl=saturate(L.y);
       float3 direct=6.0*sun*(1-fresnelWater(nl))*nl/sunDown;
       // HG phase between incoming sunlight and the outgoing ray to the eye.
       float mu=clamp(dot(beam,-ray),-1,1);
       const float g=.48;
       float phase=(1-g*g)/(4*PI*pow(1+g*g-2*g*mu,1.5));
       // Sun travels s*down/sunDown, camera ray travels s. Integrate exp(-k*s).
       float3 k=extinction*(1+down/sunDown);
       float3 T=exp(-k*dist);
       float3 volume=direct*phase*scatter*(1-T)/k;
       // Approximate the diffuse sky hemisphere by an oblique incident field.
       // Sand reflects this light upwards even where direct sunlight is weak.
       float3 ambient=waterAmbient(L.y);
       float3 ka=extinction*(1+down/.78);
       float3 Ta=exp(-ka*dist);
       volume+=ambient*scatter*(1-Ta)/(PI*ka);
       float2 uv=bed.xz-beam.xz*(dist*down/sunDown);
       float filter=1-smoothstep(.025,.18,max(length(ddx(uv)),length(ddy(uv))));
       float pattern=caustic(uv,_Motion.x);
       float focus=lerp(1,pattern,filter*saturate(_Motion.y*2.4)*exp(-.09*dist));
       float sandGrain=cos(dot(bed.xz,float2(2.4,1.3))+.9*sin(bed.z*2.2));
       float3 sandAlbedo=float3(.66,.64,.49)*(1+.073*sandGrain*filter);
       float3 sand=sandAlbedo*(direct*sunDown*T*focus+ambient*Ta)/PI;

       // Light may enter a raised wave through its sun-facing side. Use a
       // short path near the crest to approximate this contribution.
       float upperFace=smoothstep(-.18,.44,world.y);
       float compressed=smoothstep(-.05,.57,compression);
       float crest=upperFace*lerp(.58,1,compressed)*saturate(_Motion.y*2);
       float crestPath=1.25;
       float3 crestLight=(ambient*4.1+sun*(1.5+3.4*L.y))*scatter
                         *exp(-extinction*crestPath);
       volume+=crest*crestLight;
       return _Water.x*volume+_Water.w*sand;
   }
   // Analytical derivative of a compact radial kernel on a triangular lattice.
   float2 cornerSlope(float2 cell,float2 r) {
       float3 h=frac(cell.xyx*float3(.1031,.1030,.0973));
       h+=dot(h,h.yzx+33.33);
       float2 g=frac((h.xx+h.yz)*h.zy)*2-1;
       float w=max(.5-dot(r,r),0);
       return 65*w*w*w*(w*g-8*dot(g,r)*r);
   }
   float2 ripple(float2 p) {
       float2 cell=floor(p+(p.x+p.y)*.366025404);
       float2 r=p-cell+(cell.x+cell.y)*.211324865;
       float2 side=r.x>r.y?float2(1,0):float2(0,1);
       return cornerSlope(cell,r)+cornerSlope(cell+side,r-side+.211324865)
           +cornerSlope(cell+1,r-.577350269);
   }
   float cellHash(float2 p) {
       float3 q=frac(p.xyx*float3(.1031,.0973,.11369));
       q+=dot(q,q.yzx+33.33);
       return frac((q.x+q.y)*q.z);
   }
   float glitterCell(float2 p,float time,float phaseSeed) {
       float2 cell=floor(p);
       float seed=cellHash(cell+phaseSeed);
       float2 center=.21+.58*float2(cellHash(cell+17.5),cellHash(cell-23.1));
       float size=cellHash(cell+51.2);
       float radius=lerp(.060,.161,size*size);
       float angle=(cellHash(cell+7.3)-.5)*1.55;
       float2 axis=float2(cos(angle),sin(angle));
       float2 displacement=frac(p)-center;
       float2 offset=float2(dot(displacement,axis),dot(displacement,float2(-axis.y,axis.x)));
       float tilt=lerp(1.30,2.45,seed);
       float distanceToCenter=.20*abs(offset.x)+length(float2(.76*offset.x,tilt*offset.y));
       float pixel=max(length(ddx(p)),length(ddy(p)));
       float aa=min(.080,.59*pixel);
       float spot=1-smoothstep(max(.01,radius-aa),radius+aa,distanceToCenter);
       float twinkle=smoothstep(-.27,.80,cos(time*lerp(2.2,5.4,seed)+seed*31.4));
       float coverage=1-smoothstep(.56,1.9,pixel);
       return spot*coverage*lerp(.07,1,twinkle)*lerp(.25,1,seed);
   }
   float sunGlitter(float2 x,float t,float3 N,float3 V,float3 L,float3 H) {
       float viewCos=saturate(dot(N,V));
       float sunCos=max(0,dot(N,L));
       float halfwayCos=saturate(dot(N,H));
       float lowSun=1-smoothstep(.06,.35,L.y);

       float alpha=lerp(.039,.073,lowSun);
       float alpha2=alpha*alpha;
       float q=halfwayCos*halfwayCos*(alpha2-1)+1;
       float distribution=alpha2/(PI*q*q);
       float ggx=distribution*smith(viewCos,alpha2)*smith(sunCos,alpha2)
                 *fresnelWater(saturate(dot(V,H)))/(4*max(.002,viewCos));

       // The wider envelope at shallow sun angles represents unresolved
       // capillary slopes. Sparse, drifting footprints carry the specular energy.
       float angularError=1-halfwayCos;
       float envelope=1-smoothstep(lerp(.0025,.006,lowSun),lerp(.017,.041,lowSun),angularError);
       float2 capillaryFlow=.20*ripple(x*.74+float2(.13,.28)*t);
       float nearField=glitterCell(x*float2(4.6,3.25)+capillaryFlow+t*float2(.72,.86),2.6*t,3.5);
       float middleField=glitterCell(x*float2(1.52,.56)+capillaryFlow+t*float2(-.24,.36),1.5*t,16.1);
       float farField=glitterCell(x*float2(.61,.095)+t*float2(.12,.19),t,31.7);
       float nearWeight=1-smoothstep(8,24,x.y);
       float farWeight=smoothstep(22,65,x.y);
       float facets=nearField*nearWeight+middleField*(1-nearWeight)*(1-farWeight)+farField*farWeight;
       return (ggx/(ggx+lerp(.43,.065,lowSun)))*envelope*facets
              *lerp(8.2,12.5,lowSun)*(1-smoothstep(155,450,x.y));
   }
   float4 frag(Vary i):SV_Target {
       float3 V=normalize(_WorldSpaceCameraPos-i.world),L=_OceanSun.xyz;
       float2 x=i.baseXZ;
       float detail=detailLevel(x.y);
       [branch] if(detail<=0) {
           float3 distant=applyRainMist(distantWater(V,L),i.world,V);
           return float4(displayColor(distant),1);
       }
       float3 H=normalize(V+L);
       float3 N=normalize(i.normalWS);
       float t=_Motion.x;
       // Ripple normals break up the direct sun reflection at several scales.
       float footprint=max(length(ddx(x)),length(ddy(x)));
       float2 p=x*float2(.86,1);
       float2 fine=.035*ripple(p*.73+float2(.19,.83)*t)*(1-smoothstep(.18,.66,footprint))
                  +.025*ripple(p*1.97+float2(-.31,1.53)*t)*(1-smoothstep(.08,.26,footprint))
                  +.017*ripple(p*4.67+float2(.66,2.21)*t)*(1-smoothstep(.03,.11,footprint))
                  +.009*ripple(x*11.3+float2(-.57,3.71)*t)*(1-smoothstep(.012,.046,footprint));
       N.xz+=fine*float2(.89,1)*_Motion.y;
       N=normalize(N);
       float3 sun=directSunlight(EYE)*cloudSunTransmission(L);
       float3 reflectionNormal=normalize(lerp(float3(0,1,0),N,.47));
       float3 reflectedRay=reflect(-V,reflectionNormal);
       reflectedRay.y=max(.022,reflectedRay.y);
       reflectedRay=normalize(reflectedRay);
       float3 reflected=compressSkyReflection(compositeClouds(skyLight(reflectedRay),reflectedRay,
                                                             cloudReflection(reflectedRay)));
       // Average fine normal tilt for the sky Fresnel term at silhouette pixels.
       float viewUp=saturate(V.y);
       float meanViewCos=.67*saturate(dot(N,V))+.33*viewUp;
       float F=fresnelWater(meanViewCos);
       float3 deep=waterLight(i.world,V,N,L,sun,i.crest);
       float3 color=(1-F)*deep+_Optics.z*F*reflected;
       // Thin maritime air perspective makes the distant horizon continuous.
       float haze=1-smoothstep(.001,.024,viewUp);
       if(haze>0 && _Optics.z>.5 && _OceanOvercast<.5)
           color=lerp(color,skyLight(-V),haze*.99);
       float solarFlash=sunGlitter(x,t,N,V,L,H);
       color+=_Optics.w*solarFlash*sun*(1-.66*haze);
       color=overcastWaterColor(color,viewUp);
       if(detail<1)
           color=lerp(distantWater(V,L),color,detail);
       color=applyRainMist(color,i.world,V);
       return float4(displayColor(color),1);
   }
   ENDHLSL
  }
 }
}
