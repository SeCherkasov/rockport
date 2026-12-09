#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=0) uniform waterVBlock {
    vec4 waterV_WorldViewProj[4];
    vec4 waterV_WorldView[4];
    vec4 waterV_LocalEyePos;
    vec4 waterV_LightDirVec;
    vec4 waterV_Fog_Br_Plus_Bm;
    vec4 waterV_Fog_One_Over_BrBm;
    vec4 waterV_Fog_Const_1;
    vec4 waterV_Fog_Const_2;
    vec4 waterV_Fog_Const_3;
    vec4 waterV_Fog_DistanceScale;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
vec4 multiplyRows(vec4 p,vec4 r[4]){return vec4(dot(p,r[0]),dot(p,r[1]),dot(p,r[2]),dot(p,r[3]));}
void fog(float distanceToEye,float cosTheta,out vec3 add,out vec3 modulate){
    float distanceScaled=min(distanceToEye*waterV_Fog_DistanceScale.x,7000.0);
    vec3 extinction=exp(-waterV_Fog_Br_Plus_Bm.xyz*distanceScaled);
    modulate=clamp(extinction,0.0,1.0);
    float phase=inversesqrt(waterV_Fog_Const_3.y+waterV_Fog_Const_3.z*cosTheta);
    phase=phase*phase*phase*waterV_Fog_Const_3.x;
    add=clamp((waterV_Fog_Const_1.xyz*(1.0+cosTheta*cosTheta)+waterV_Fog_Const_2.xyz*phase)*waterV_Fog_One_Over_BrBm.xyz*(1.0-extinction)*waterV_Fog_Const_3.w,0.0,1.0);
}
// Source waterseashader.fx: wave derivatives/tangent basis have no live output; pWorld is unchanged.
layout(location=0) in vec4 position;layout(location=3) in vec4 tex;
layout(location=0) out vec4 localPosition;layout(location=1) out vec2 uv;layout(location=2) out vec4 reflectionProjection;layout(location=3) out vec2 originalUv;layout(location=4) out vec3 fogAdd;layout(location=5) out vec3 fogMod;
void main(){gl_Position=multiplyRows(position,waterV_WorldViewProj);reflectionProjection=gl_Position;gl_Position.xy+=renderParameters[3].xy*gl_Position.w;localPosition=position;uv=position.xy*.009;originalUv=tex.xy;vec4 view=normalize(waterV_LocalEyePos-position);fog(dot(position,waterV_WorldView[2]),dot(normalize(waterV_LightDirVec.xyz),view.xyz),fogAdd,fogMod);}
