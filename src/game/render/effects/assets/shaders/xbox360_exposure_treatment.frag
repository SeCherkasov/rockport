#version 460 core
// Equations and operation order from Xbox 360 shader sources 4.2/visualtreatment.fx.
layout(std140,binding=1) uniform XboxTreatment {
    vec4 curveCoeffs[4];
    vec4 visual; // brightness, vignette, desaturation, combinedBrightness
    vec4 hdr; // vignetteScale, adaptiveLumCoeff, bloomScale, branching
    vec4 depthOfField; // focalDistance, focalWidth, scale, enabled
    vec4 blur; // motion bias, radial strength, HDR enabled, unused
};
layout(binding=22) uniform sampler2D sceneImage;
layout(binding=23) uniform sampler2D scaledLuminance;
layout(binding=24) uniform sampler2D vignetteImage;
layout(binding=25) uniform sampler2D bloomImage;
layout(binding=26) uniform sampler2D defocusImage;
layout(binding=27) uniform sampler2D depthImage;
layout(location=0) in vec4 tex01;
layout(location=1) in vec4 tex23;
layout(location=2) in vec4 tex45;
layout(location=3) in vec4 tex67;
layout(location=0) out vec4 colour0;
layout(binding=28) uniform sampler2D exposureImage;
void main() {
    vec4 exposure=texelFetch(exposureImage,ivec2(0),0);
    vec4 vignette=texture(vignetteImage,vec2(tex01.x,tex01.y*hdr.x));
    float zDist=1.0/(1.0-texture(depthImage,tex01.xy).x);
    vec4 original=texture(sceneImage,tex01.xy);
    vec3 radial=(original.rgb*3.0+texture(sceneImage,tex01.zw).rgb*3.0
        +texture(sceneImage,tex23.xy).rgb*2.0+texture(sceneImage,tex23.zw).rgb*2.0
        +texture(sceneImage,tex45.xy).rgb*2.0+texture(sceneImage,tex45.zw).rgb*1.5
        +texture(sceneImage,tex67.xy).rgb*1.5+texture(sceneImage,tex67.zw).rgb)/16.0;
    float blurDepth=clamp(-zDist/300.0+1.2,0.0,1.0);
    bool branching=hdr.w!=0.0;
    float motionMask=branching?clamp(vignette.x+blur.x,0.0,1.0):vignette.x+blur.x;
    float mask=motionMask*blurDepth+vignette.w*blur.y;
    vec3 result=mix(original.rgb,radial,branching?mask:clamp(mask,0.0,1.0));
    if(branching && depthOfField.w!=0.0) {
        float amount=clamp(depthOfField.z*(abs(zDist-depthOfField.x)-depthOfField.y),0.0,1.0);
        result=mix(result,texture(defocusImage,tex01.xy).rgb,amount);
    }
    float luma=dot(result,vec3(0.2125,0.7154,0.0721));
    float reducedLuma=texture(scaledLuminance,tex01.xy).a;
    vec4 curve=((curveCoeffs[3]*reducedLuma+curveCoeffs[2])*reducedLuma+curveCoeffs[1])*reducedLuma+curveCoeffs[0];
    vec3 desaturated=vec3(luma)+visual.z*(result-vec3(luma));
    result=desaturated*curve.x+curve.yzw*result;
    result+=vec3(vignette.y*visual.y);
    if(branching) {
        result*=visual.x*vignette.z;
        if(blur.z!=0.0) result=result*exposure.y+texture(bloomImage,tex01.xy).rgb*hdr.z;
    } else {
        result*=vignette.z*exposure.z;
        result+=texture(bloomImage,tex01.xy).rgb*hdr.z;
    }
    colour0=vec4(result,original.a);
}
