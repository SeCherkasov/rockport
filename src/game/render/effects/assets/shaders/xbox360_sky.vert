// Xbox profile: shader sources 4.2; see source function names below.
#version 460 core
layout(std140,binding=0) uniform VertexMaterial {
    vec4 material_CloudScroll;
    vec4 material_Fog_Br_Plus_Bm;
    vec4 material_Fog_Const_1;
    vec4 material_Fog_Const_2;
    vec4 material_Fog_Const_3;
    vec4 material_Fog_One_Over_BrBm;
    vec4 material_LocalEyePos;
    vec4 material_LocalLightVec;
    vec4 material_WorldViewProj[4];
    vec4 material_MipMapBias;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(location=0) in vec4 input_position;
layout(location=1) in vec4 input_texCoord;
layout(location=2) in vec4 input_texCoord1;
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


layout(location=3) in vec4 input_colour;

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

// sky.fx::vertex_shader. COLOR0 needs vertex metadata at location 3.
void main(){
    texCoord0=vec4(0);texCoord1=vec4(0);texCoord2=vec4(0);texCoord3=vec4(0);texCoord4=vec4(0);texCoord5=vec4(0);texCoord6=vec4(0);texCoord7=vec4(0);diffuseColour=vec4(0);specularColour=vec4(0);fogCoordinate=vec4(0);
    gl_Position=projectPosition(input_position);
    gl_Position.xy+=renderParameters[3].xy*gl_Position.w;
    texCoord0=input_texCoord;texCoord1=input_texCoord1;
    texCoord2=input_texCoord;texCoord3=input_texCoord;
    texCoord0.w=material_MipMapBias.x;texCoord1.w=material_MipMapBias.x;
    texCoord2.w=material_MipMapBias.x;texCoord3.w=material_MipMapBias.x;
    texCoord2.x-=material_CloudScroll.x;
    texCoord0.x-=material_CloudScroll.x*0.4;
    texCoord3.x-=material_CloudScroll.x*0.2+0.3;texCoord3.y-=0.05;
    diffuseColour=input_colour;
    float distanceToEye=10000.0+10000.0*(1.0-input_position.z/3300.0);
    float cosTheta=dot(normalize(material_LocalLightVec.xyz),normalize(material_LocalEyePos.xyz-input_position.xyz));
    vec3 add,modulate;scatter(distanceToEye,cosTheta,add,modulate);
    texCoord4=vec4(add,0);texCoord5=vec4(modulate,0);
}
