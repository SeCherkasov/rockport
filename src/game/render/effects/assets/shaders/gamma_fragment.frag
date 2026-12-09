#version 460 core
layout(std140,binding=1) uniform ScreenCalibration {
    vec4 calibration; // reciprocal gamma, brightness multiplier, Xbox preset, unused
};
layout(binding=22) uniform sampler2D scene;
layout(location=0) in vec2 uv;
layout(location=0) out vec4 colour;
// ConsoleGamma from the supplied WidescreenFix shader (binary32 constants).
vec3 ConsoleGamma(vec3 x) {
    x=max(x,vec3(0));
    vec3 a=0.541901*x;
    vec3 b=pow(x,vec3(1.13465))*(1-exp2(-13.53054*x));
    return mix(a,b,clamp(6.56649*x+0.311465,0,1));
}
void main() {
    vec4 source=texture(scene,uv);
    vec3 x=source.rgb;
    bool console=calibration.z!=0.0;
    if(console) x=ConsoleGamma(x);
    // Preserve the preset result exactly at neutral settings; even pow(x,1)
    // can round differently on a GPU. Calibration follows the profile curve.
    if(calibration.x!=1.0) x=pow(max(x,vec3(0)),vec3(calibration.x));
    if(calibration.y!=1.0) x*=calibration.y;
    colour=vec4(x,console?1.0:source.a);
}
