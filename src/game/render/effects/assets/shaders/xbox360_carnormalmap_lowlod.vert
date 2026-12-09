#version 460 core
// Source: shader sources 4.2/carnormalmap.fx::vertex_shader_lowlod (default flags).
layout(std140,binding=0) uniform XboxCarVertex {
    vec4 v_WorldViewProj[4];
    vec4 v_WorldView[4];
    vec4 v_LocalDirectionMatrix[4];
    vec4 v_LocalColourMatrix[4];
    vec4 v_ShadowTransform[4];
    vec4 v_LocalEyePos;
    vec4 v_MetallicScale;
    vec4 v_SpecularHotSpot;
    vec4 v_DiffuseMin;
    vec4 v_DiffuseRange;
    vec4 v_SpecularMin;
    vec4 v_SpecularRange;
    vec4 v_EnvmapMin;
    vec4 v_EnvmapRange;
    vec4 v_SpecularPower;
    vec4 v_EnvmapPower;
    vec4 v_ShadowColour;
    vec4 v_DoCarShadowMap;
    vec4 v_ShadowMapEnabled;
    vec4 v_ShadowMapBias;
    vec4 v_ShadowMapScaleX;
    vec4 v_ShadowMapScaleY;
    vec4 v_RVMWorldBrightness;
    vec4 v_Desaturation;
    vec4 v_Coeffs0;
    vec4 v_Coeffs1;
    vec4 v_Coeffs2;
    vec4 v_Coeffs3;
    vec4 v_CombinedBrightness;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(location=0) in vec4 input_position;
layout(location=1) in vec4 input_normal;
layout(location=2) in vec4 input_colour;
layout(location=3) in vec4 input_uv;
vec4 multiplyRows(vec4 p,vec4 rows[4]){return vec4(dot(p,rows[0]),dot(p,rows[1]),dot(p,rows[2]),dot(p,rows[3]));}
vec3 lightColumn(int i){return v_LocalDirectionMatrix[i].xyz;}
layout(location=0) out vec4 diffuseColour;
layout(location=1) out vec4 specularColour;
layout(location=2) out vec4 environmentCoordinate;
layout(location=3) out vec4 uv;
layout(location=4) out vec4 shadowProjection;
layout(location=5) out vec4 viewVector;
layout(location=6) out vec3 normalVector;
layout(location=7) out vec3 light0;
layout(location=8) out vec3 light1;
layout(location=9) out vec3 localPosition;
vec3 colourRow(int i){return vec3(v_LocalColourMatrix[0][i],v_LocalColourMatrix[1][i],v_LocalColourMatrix[2][i]);}
// The supplied car.fx.o lowers pixel powers through LOG/MUL/EXP.
// D3D9 LOG(0) is -FLT_MAX, so its exact zero-base/zero-exponent result is 1.
float sourceCarPow(float base,float exponent){
    if(base==0.0 && exponent==0.0)return 1.0;
    return pow(base,exponent);
}
void main(){
    gl_Position=multiplyRows(input_position,v_WorldViewProj);gl_Position.xy+=renderParameters[3].xy*gl_Position.w;
    normalVector=input_normal.xyz;uv=input_uv;localPosition=input_position.xyz;
    vec3 eyeDelta=v_LocalEyePos.xyz-input_position.xyz;
    vec3 view=normalize(eyeDelta);
    float vdotn=max(dot(view,normalVector),0.01);
    diffuseColour=v_DiffuseMin+vdotn*v_DiffuseRange;
    specularColour=v_SpecularMin+pow(vdotn,v_SpecularPower.x)*v_SpecularRange;
    float envFacing=pow(vdotn,v_EnvmapPower.x);
    light0=lightColumn(0);light1=lightColumn(1);
    environmentCoordinate=vec4(multiplyRows(vec4(2.0*vdotn*normalVector-view,0),v_WorldView).xyz,1);
    viewVector=vec4(eyeDelta,clamp(length(eyeDelta)*-0.25+1.2,0.0,1.0));

    shadowProjection=multiplyRows(input_position,v_ShadowTransform);
    specularColour.a=2.0*input_colour.r*(v_EnvmapMin.x+envFacing*v_EnvmapRange.x);
    viewVector=vec4(view,1);
    vec3 diffuse=clamp(dot(normalVector,light0)+0.3,0.0,1.0)*colourRow(0);
    diffuse+=clamp(dot(normalVector,light1)+0.3,0.0,1.0)*colourRow(1);
    diffuseColour.rgb*=diffuse*input_colour.r;
    float nDotL=dot(normalVector,light0);
    float rdotv=clamp(dot(2.0*normalVector*nDotL-light0,view),0.0,1.0);
    vec3 spec=(sourceCarPow(rdotv,v_SpecularPower.x)*0.7+sourceCarPow(rdotv,v_SpecularPower.x*100.0)*v_SpecularHotSpot.x)*colourRow(0);
    specularColour.rgb*=spec*input_colour.r*diffuseColour.a;
}
