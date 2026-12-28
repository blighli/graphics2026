Shader "Ocean/VolumeCloudAtlas" {
    SubShader {
        Cull Off ZWrite Off ZTest Always
        Pass {
            HLSLPROGRAM
            #pragma target 4.5
            #pragma vertex vert
            #pragma fragment frag
            #include "../Optics.hlsl"

            Texture3D<float> _DensityVolume;
            SamplerState sampler_DensityVolume;
            float3 _VolumeOffset;
            float _DensityMultiplier;
            float _RainVolume;
            static const float3 BOX_MIN=float3(-4600,290,2050);
            static const float3 BOX_MAX=float3(5200,2810,8250);
            static const float3 TOWER_MARCH_MIN=float3(-3500,290,3520);
            static const float3 TOWER_MARCH_MAX=float3(3990,2800,8250);
            static const float RAIN_BASE=410;
            static const float RAIN_TOP=1320;
            static const float CLOUD_EXTINCTION=.0072;

            struct Vary {
                float4 position:SV_POSITION;
                float2 uv:TEXCOORD0;
            };
            Vary vert(float3 position:POSITION,float2 uv:TEXCOORD0) {
                Vary o;
                o.position=TransformObjectToHClip(position);
                o.uv=uv;
                return o;
            }
            float sampleDensity(float3 position) {
                float3 uv;
                if(_RainVolume>.5)
                    uv=float3(position.x/8830,(position.y-RAIN_BASE)/(RAIN_TOP-RAIN_BASE),position.z/7900);
                else
                    uv=(position-BOX_MIN)/(BOX_MAX-BOX_MIN);
                return _DensityVolume.SampleLevel(sampler_DensityVolume,uv,0)*_DensityMultiplier;
            }
            bool intersectVolume(float3 origin,float3 ray,out float enter,out float leave) {
                float3 safeRay=lerp(ray,float3(.0001,.0001,.0001),1-step(.0001,abs(ray)));
                float3 a=(TOWER_MARCH_MIN-origin)/safeRay;
                float3 b=(TOWER_MARCH_MAX-origin)/safeRay;
                float3 lower=min(a,b),upper=max(a,b);
                enter=max(0,max(lower.x,max(lower.y,lower.z)));
                leave=min(upper.x,min(upper.y,upper.z));
                return leave>enter;
            }
            float rainSunDepth(float3 position,float3 sun) {
                // Closely spaced samples resolve the edge. The longer steps
                // capture self-shadowing from thicker parts of the cloud.
                float opticalDepth=sampleDensity(position+sun*35)*70
                                  +sampleDensity(position+sun*125)*110
                                  +sampleDensity(position+sun*265)*170
                                  +sampleDensity(position+sun*480)*260
                                  +sampleDensity(position+sun*810)*400
                                  +sampleDensity(position+sun*1300)*580;
                return opticalDepth*CLOUD_EXTINCTION;
            }
            float towerSunDepth(float3 position,float3 sun,float3 inverseSun,float3 exitPlanes) {
                // March all the way out of the cloud bounds. Closely spaced
                // steps near the sample preserve the illumination of thin rims.
                float3 exitDistance=(exitPlanes-position)*inverseSun;
                float travel=max(0,min(exitDistance.x,min(exitDistance.y,exitDistance.z)));
                float opticalDepth=0;
                const int LightSteps=9;
                [unroll] for(int lightStep=0;lightStep<LightSteps;lightStep++) {
                    float nearEdge=lightStep/(float)LightSteps;
                    float farEdge=(lightStep+1)/(float)LightSteps;
                    float start=travel*nearEdge*nearEdge;
                    float end=travel*farEdge*farEdge;
                    opticalDepth+=sampleDensity(position+sun*((start+end)*.5))*(end-start);
                }
                return opticalDepth*CLOUD_EXTINCTION;
            }
            float phaseHG(float cosine,float g) {
                return (1-g*g)/pow(max(.02,1+g*g-2*g*cosine),1.5);
            }
            float4 frag(Vary i):SV_Target {
                // Store premultiplied radiance and opacity as functions of direction.
                float azimuth=(i.uv.x*2-1)*1.72;
                float viewElevation=i.uv.y*1.26;
                bool rain=_RainVolume>.5;
                float elevation=rain?max(.038,viewElevation):viewElevation;
                float c=cos(elevation);
                float3 ray=float3(sin(azimuth)*c,sin(elevation),cos(azimuth)*c);
                float3 origin=float3(0,3,0)-_VolumeOffset;
                float enter,leave;
                if(rain) {
                    enter=(RAIN_BASE-origin.y)/ray.y;
                    leave=(RAIN_TOP-origin.y)/ray.y;
                } else if(!intersectVolume(origin,ray,enter,leave)) {
                    return 0;
                }

                int viewSteps=rain?48:80;
                float stride=(leave-enter)/viewSteps;
                float3 sun=_OceanSun.xyz;
                float3 sunColor=directSunlight(EYE+float3(0,.95,0));
                float3 upperSunColor=rain?sunColor:directSunlight(EYE+float3(0,2.35,0));
                float3 safeSun=lerp(sun,float3(.0001,.0001,.0001),1-step(.0001,abs(sun)));
                float3 inverseSun=rcp(safeSun);
                float3 exitPlanes=lerp(TOWER_MARCH_MIN,TOWER_MARCH_MAX,step(0,safeSun));
                float day=smoothstep(-.035,.37,sun.y);
                float daylightFill=smoothstep(.09,.39,sun.y);
                float phase=min(4.8,.68*phaseHG(dot(ray,sun),.57)+.32*phaseHG(dot(ray,sun),-.20));
                // Without direct sunlight the cloud is lit by the cool upper
                // sky. Its irradiance falls sharply at grazing sun angles.
                float3 ambient=_OceanSunTint*lerp(float3(.031,.049,.095),float3(.31,.48,.73),daylightFill);
                float3 rainAmbient=_OceanSunTint*lerp(float3(.051,.066,.090),float3(.212,.252,.309),day);
                float3 radiance=0;
                float trans=1;

                [loop] for(int stepIndex=0;stepIndex<viewSteps;stepIndex++) {
                    float3 samplePosition=origin+ray*(enter+(stepIndex+.5)*stride);
                    float density=sampleDensity(samplePosition);
                    [branch] if(density>.003) {
                        float toSun=rain?rainSunDepth(samplePosition,sun)
                                       :towerSunDepth(samplePosition,sun,inverseSun,exitPlanes);
                        float verticalShade=exp(-.82*sampleDensity(samplePosition+float3(0,190,0))
                                                -1.1*sampleDensity(samplePosition+float3(0,400,0)));
                        float altitude=smoothstep(425,2380,samplePosition.y);
                        float forwardScatter=exp(-toSun);
                        float diffuseScatter=lerp(.026,.24,daylightFill)
                                            *exp(-lerp(.60,.28,daylightFill)*toSun);
                        float3 incidentSun=lerp(sunColor,upperSunColor,altitude);
                        float3 energy=ambient*(.45+.52*verticalShade+.38*altitude*daylightFill)
                                     +incidentSun*(.48+1.18*phase)*(forwardScatter+diffuseScatter);
                        if(rain) {
                            float sideA=sampleDensity(samplePosition+float3(-210,80,95));
                            float sideB=sampleDensity(samplePosition+float3(185,80,-100));
                            float heightInDeck=saturate((samplePosition.y-RAIN_BASE)/(RAIN_TOP-RAIN_BASE));
                            float contrast=clamp(.33+.88*verticalShade+.86*heightInDeck+.64*(sideB-sideA),.27,1.56);
                            energy=rainAmbient*contrast+sunColor*.08*exp(-.44*toSun);
                        }
                        float segmentOpacity=1-exp(-density*CLOUD_EXTINCTION*stride);
                        radiance+=trans*segmentOpacity*energy;
                        trans*=1-segmentOpacity;
                        if(trans<.008) {
                            trans=0;
                            break;
                        }
                    }
                }
                if(rain) {
                    // The unresolved distant cloud deck closes the horizon.
                    // Blend only the deck's own radiance as the ray grazes it.
                    float mist=1-smoothstep(.01,.20,viewElevation);
                    float3 distant=rainAmbient*lerp(1.10,1.56,day);
                    return float4(lerp(radiance+trans*rainAmbient,distant,mist*.81),1);
                }
                return float4(radiance,1-trans);
            }
            ENDHLSL
        }
    }
}
