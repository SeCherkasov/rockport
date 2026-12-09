// Xbox profile: shader sources 4.2; see source function names below.
#version 460 core
layout(std140,binding=0) uniform VertexMaterial {
    vec4 material_AmbientColour;
    vec4 material_DiffuseColour;
    vec4 material_FogValue;
    vec4 material_Fog_Br_Plus_Bm;
    vec4 material_Fog_Const_1;
    vec4 material_Fog_Const_2;
    vec4 material_Fog_Const_3;
    vec4 material_Fog_One_Over_BrBm;
    vec4 material_LocalEyePos;
    vec4 material_LocalLightVec;
    vec4 material_WorldViewProj[4];
    vec4 material_Params;
    vec4 material_WorldView[4];
    vec4 material_Fog_DistanceScale;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(location=0) in vec4 input_position;
layout(location=1) in vec4 input_normal;
layout(location=2) in vec4 input_colour;
layout(location=3) in vec4 input_texCoord;
layout(location=0) out vec4 texCoord0;
layout(location=1) out vec4 texCoord1;
layout(location=2) out vec4 texCoord2;
layout(location=3) out vec4 texCoord3;
layout(location=4) out vec4 texCoord4;
layout(location=5) out vec4 texCoord5;
layout(location=6) out vec4 texCoord6;
layout(location=7) out vec4 texCoord7;
layout(location=8) out vec4 diffuseColour;
layout(location=9) out vec4 specularColour;
layout(location=10) out vec4 fogCoordinate;



// lightscattering.h::CalcFogNoDistScale (4.2).
void scatter(float distanceToEye,float cosTheta,out vec3 add,out vec3 modulate){
    vec3 extinction=exp(-material_Fog_Br_Plus_Bm.xyz*distanceToEye);
    modulate=clamp(extinction,0.0,1.0);
    float phase= inversesqrt(material_Fog_Const_3.y+material_Fog_Const_3.z*cosTheta);
    phase=phase*phase*phase*material_Fog_Const_3.x;
    vec3 rayleigh=material_Fog_Const_1.xyz*(1.0+cosTheta*cosTheta);
    vec3 mie=material_Fog_Const_2.xyz*phase;
    add=clamp((rayleigh+mie)*material_Fog_One_Over_BrBm.xyz*(1.0-extinction)*material_Fog_Const_3.w,0.0,1.0);
}
vec4 projectPosition(vec4 p){return vec4(dot(p,material_WorldViewProj[0]),dot(p,material_WorldViewProj[1]),dot(p,material_WorldViewProj[2]),dot(p,material_WorldViewProj[3]));}

// trees.fx::vertex_shader. Existing vertex attribute locations are preserved.
void main(){
    texCoord0=vec4(0);texCoord1=vec4(0);texCoord2=vec4(0);texCoord3=vec4(0);texCoord4=vec4(0);texCoord5=vec4(0);texCoord6=vec4(0);texCoord7=vec4(0);diffuseColour=vec4(0);specularColour=vec4(0);fogCoordinate=vec4(0);
    gl_Position=projectPosition(input_position);
    gl_Position.xy+=renderParameters[3].xy*gl_Position.w;
    texCoord0=input_texCoord;texCoord0.w=material_Params.z;
    diffuseColour=input_colour;
    float ndotl=clamp(dot(input_normal.xyz,material_LocalLightVec.xyz),0.0,1.0);
    texCoord1=material_Params.y*clamp(ndotl+material_Params.w,0.0,1.0)*material_DiffuseColour;
    float distanceToEye=dot(input_position,material_WorldView[2]);
    float cosTheta=dot(normalize(material_LocalLightVec.xyz),normalize(material_LocalEyePos.xyz-input_position.xyz));
    vec3 add,modulate;
    scatter(min(distanceToEye*material_Fog_DistanceScale.x,7000.0),cosTheta,add,modulate);
    texCoord2=vec4(add,0);texCoord3=vec4(modulate,0);
}
