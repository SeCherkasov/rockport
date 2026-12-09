#version 460 core
// Source: shader sources 4.2/carnormalmap.fx::pixel_shader_lowlod (default flags).
layout(std140,binding=1) uniform XboxCarFragment {
    vec4 f_WorldViewProj[4];
    vec4 f_WorldView[4];
    vec4 f_LocalDirectionMatrix[4];
    vec4 f_LocalColourMatrix[4];
    vec4 f_ShadowTransform[4];
    vec4 f_LocalEyePos;
    vec4 f_MetallicScale;
    vec4 f_SpecularHotSpot;
    vec4 f_DiffuseMin;
    vec4 f_DiffuseRange;
    vec4 f_SpecularMin;
    vec4 f_SpecularRange;
    vec4 f_EnvmapMin;
    vec4 f_EnvmapRange;
    vec4 f_SpecularPower;
    vec4 f_EnvmapPower;
    vec4 f_ShadowColour;
    vec4 f_DoCarShadowMap;
    vec4 f_ShadowMapEnabled;
    vec4 f_ShadowMapBias;
    vec4 f_ShadowMapScaleX;
    vec4 f_ShadowMapScaleY;
    vec4 f_RVMWorldBrightness;
    vec4 f_Desaturation;
    vec4 f_Coeffs0;
    vec4 f_Coeffs1;
    vec4 f_Coeffs2;
    vec4 f_Coeffs3;
    vec4 f_CombinedBrightness;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(binding=22) uniform sampler2D diffuseImage;
layout(binding=23) uniform samplerCube environmentImage;
layout(location=0) out vec4 colour0;
void alphaTest(vec4 colour){
    if(renderParameters[0].x==0.0)return;
    float a=floor(clamp(colour.a,0.0,1.0)*255.0+0.5),r=renderParameters[0].y;
    int f=int(renderParameters[0].z);
    bool pass=f==7||(f==1&&a<r)||(f==2&&a==r)||(f==3&&a<=r)||(f==4&&a>r)||(f==5&&a!=r)||(f==6&&a>=r);
    if(!pass)discard;
}
layout(location=0) in vec4 diffuseColour;
layout(location=1) in vec4 specularColour;
layout(location=2) in vec4 environmentCoordinate;
layout(location=3) in vec4 uv;
layout(location=4) in vec4 shadowProjection;
layout(location=5) in vec4 viewVector;
layout(location=6) in vec3 normalVector;
layout(location=7) in vec3 light0;
layout(location=8) in vec3 light1;
layout(location=9) in vec3 localPosition;
void main(){
    vec4 base=texture(diffuseImage,uv.xy);
    vec3 environment=texture(environmentImage,environmentCoordinate.xyz).rgb*specularColour.a;
    vec3 result=diffuseColour.rgb*base.rgb;
    result+=specularColour.rgb;
    result+=diffuseColour.a*environment;
    colour0=vec4(result,diffuseColour.a*base.a);alphaTest(colour0);
}
