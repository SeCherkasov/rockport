#version 460 core
// Xbox 360 hdr.fx kernels. Luminance is the supplied alpha average, not log luminance.
layout(std140,binding=1) uniform XboxHdr {
    vec4 sampleOffsets[16];
    vec4 sampleWeights[16];
    vec4 tone; // middleGray, adaptedLum, brightPassThreshold, bloomScale
    vec4 control; // operation (XboxHdrOperation), unused, unused, unused
};
layout(binding=22) uniform sampler2D sourceImage;
layout(binding=23) uniform sampler2D auxiliaryImage;
layout(location=0) in vec2 uv;
layout(location=0) out vec4 colour0;
layout(location=1) out vec4 colour1;
const vec3 luminanceVector=vec3(0.2125,0.7154,0.0721);
// Prepared variants let the driver eliminate unrelated operation branches.
// The default retains the generic shader and its live uniform selection.
layout(constant_id=0) const int fixedOperation=-1;
layout(constant_id=1) const int pairedOutput=0;
layout(binding=28) uniform sampler2D exposureImage;
void main() {
    vec4 exposure=texelFetch(exposureImage,ivec2(0),0);
    int operation=fixedOperation<0 ? int(control.x) : fixedOperation;
    vec4 value=texture(sourceImage,uv);
    if(operation==0) { colour0=value; return; }
    if(operation==1) { colour0=vec4(value.rgb*value.a,dot(value.rgb,luminanceVector)); return; }
    if(operation==2) {
        vec4 sum=vec4(0.0);
        for(int i=0;i<4;++i) sum+=texture(sourceImage,uv+sampleOffsets[i].xy);
        colour0=sum*0.25; return;
    }
    if(operation==3 || operation==4) {
        vec4 sum=vec4(0.0);
        for(int i=0;i<16;++i) sum+=texture(sourceImage,uv+sampleOffsets[i].xy);
        colour0=vec4(sum.rgb,dot(sum.rgb,luminanceVector))/16.0;
        if(operation==4 && pairedOutput!=0) {
            colour1=vec4(sum.rgb*(1.0-sum.a/16.0),sum.a)/16.0;
            return;
        }
        if(operation==4 && control.y!=0.0) colour0=vec4(sum.rgb*(1.0-sum.a/16.0),sum.a)/16.0;
        return;
    }
    if(operation==5 || operation==6) {
        vec4 sum=vec4(0.0);
        int taps=operation==5?13:16;
        for(int i=0;i<taps;++i) sum+=sampleWeights[i]*texture(sourceImage,uv+sampleOffsets[i].xy);
        colour0=sum; return;
    }
    if(operation==7) {
        colour0=vec4(max(value.rgb*tone.x/(exposure.x+0.001)-vec3(tone.z),vec3(0.0)),value.a);return;
    }
    if(operation==8) {
        float sum=0.0;
        for(int i=0;i<9;++i) sum+=texture(sourceImage,uv+sampleOffsets[i].xy).a;
        colour0=vec4(vec3(sum/9.0),1.0);return;
    }
    if(operation==9) {
        colour0=vec4(value.rgb*2.0*tone.x/(exposure.x+0.001)+texture(auxiliaryImage,uv).rgb*tone.w,value.a);return;
    }
    if(operation==10) {
        // visualtreatment.fx four bilinear grabs cover the sixteen source texels.
        vec4 sum=vec4(0.0);
        for(int i=0;i<4;++i) sum+=texture(sourceImage,uv+sampleOffsets[i].xy);
        colour0=vec4(sum.rgb,dot(sum.rgb,luminanceVector))*0.25;return;
    }
    colour0=value*texture(auxiliaryImage,uv);
}
