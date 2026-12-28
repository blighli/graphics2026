float _RainMistIntensity;

float rainMistTransmission(float3 eye,float3 hit) {
    float heightA=max(0,eye.y)/7.5;
    float heightB=max(0,hit.y)/7.5;
    float delta=heightB-heightA;
    float meanDensity=exp(-.5*(heightA+heightB));
    if(abs(delta)>.01)
        meanDensity=(exp(-heightA)-exp(-heightB))/delta;
    float extinction=_RainMistIntensity*(.010+.022*_RainMistIntensity);
    return exp(-extinction*distance(eye,hit)*meanDensity);
}

float3 applyRainMist(float3 color,float3 hit,float3 towardCamera) {
    if(_RainMistIntensity<=0) return color;
    float3 horizonDirection=normalize(float3(-towardCamera.x,.035,-towardCamera.z));
    float3 haze=cloudReflection(horizonDirection).rgb;
    float transmission=rainMistTransmission(_WorldSpaceCameraPos,hit);
    return lerp(haze,color,transmission);
}
