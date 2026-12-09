#version 460 core
// Source: shader sources 4.2/worldreflect.fx::pixel_shader_lowlod (DRAW_LOWLOD_SHADOWS=0).
layout(std140,binding=1) uniform XboxWorldFragment {
    vec4 f_Brightness;
    vec4 f_ShadowMapBias;
    vec4 f_ShadowMapScaleX;
    vec4 f_ShadowMapScaleY;
    vec4 f_ShadowMapEnabled;
    vec4 f_DiffuseColour;
    vec4 f_SpecularColour;
    vec4 f_SpecularPower;
    vec4 f_LocalLightVec;
    vec4 f_IsParallexMapped;
    vec4 f_MipMapBias;
    vec4 f_SurfaceReflection;
    vec4 f_RainIntensity;
    vec4 f_AmbientColour;
    vec4 f_Lights[24];
    vec4 f_ActiveAuxiliaryLights[2];
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(binding=22) uniform sampler2D diffuseImage;
layout(binding=24) uniform sampler2D specularImage;
layout(location=0) out vec4 colour0;
layout(location=0) in vec4 uv;
layout(location=1) in vec4 shadowProjection;
layout(location=2) in vec3 lightVector;
layout(location=3) in vec3 viewVector;
layout(location=4) in vec3 surfaceNormal;
layout(location=5) in vec3 fogAdd;
layout(location=6) in vec3 fogMod;
layout(location=7) in vec4 radiosity;
layout(location=8) in vec4 sunDiffuse;
layout(location=9) in vec4 reflectionProjection;
layout(location=10) in float ndotlValue;
void alphaTest(vec4 colour){
    if(renderParameters[0].x==0.0)return;
    float a=floor(clamp(colour.a,0.0,1.0)*255.0+0.5),r=renderParameters[0].y;
    int f=int(renderParameters[0].z);
    bool pass=f==7||(f==1&&a<r)||(f==2&&a==r)||(f==3&&a<=r)||(f==4&&a>r)||(f==5&&a!=r)||(f==6&&a>=r);
    if(!pass)discard;
}
void main(){
    vec4 base=texture(diffuseImage,uv.xy,uv.w);
    vec3 spec=texture(specularImage,uv.xy,uv.w).rgb;
    vec3 result=(sunDiffuse.rgb*base.rgb+reflectionProjection.rgb*spec)*radiosity.a;
    colour0=vec4((result+base.rgb*f_AmbientColour.rgb)*f_Brightness.x,1.0);alphaTest(colour0);
}
