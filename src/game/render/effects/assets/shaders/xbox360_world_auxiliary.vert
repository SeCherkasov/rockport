#version 460 core
// auxiliarylighting_normalmap.h::vertex_shader_normalmap_auxiliary_lighting
layout(std140,binding=0) uniform XboxWorldVertex {
    vec4 v_WorldViewProj[4];
    vec4 v_WorldView[4];
    vec4 v_ShadowTransform[4];
    vec4 v_AmbientColour;
    vec4 v_DiffuseColour;
    vec4 v_LocalLightVec;
    vec4 v_LocalEyePos;
    vec4 v_TextureOffset;
    vec4 v_MipMapBias;
    vec4 v_Fog_Br_Plus_Bm;
    vec4 v_Fog_One_Over_BrBm;
    vec4 v_Fog_Const_1;
    vec4 v_Fog_Const_2;
    vec4 v_Fog_Const_3;
    vec4 v_Fog_DistanceScale;
    vec4 v_SpecularColour;
    vec4 v_SpecularPower;
    vec4 v_Lights[24];
    vec4 v_ActiveAuxiliaryLights[2];
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(location=0) in vec4 input_position;
layout(location=1) in vec4 input_normal;
layout(location=2) in vec4 input_colour;
layout(location=3) in vec4 input_uv;
layout(location=4) in vec4 input_tangent;
// lightscattering.h::CalcFog.
void fog(float distanceToEye,float cosTheta,out vec3 add,out vec3 modulate){
    float distanceScaled=min(distanceToEye*v_Fog_DistanceScale.x,7000.0);
    vec3 extinction=exp(-v_Fog_Br_Plus_Bm.xyz*distanceScaled);
    modulate=clamp(extinction,0.0,1.0);
    float phase=inversesqrt(v_Fog_Const_3.y+v_Fog_Const_3.z*cosTheta);
    phase=phase*phase*phase*v_Fog_Const_3.x;
    add=clamp((v_Fog_Const_1.xyz*(1.0+cosTheta*cosTheta)+v_Fog_Const_2.xyz*phase)*v_Fog_One_Over_BrBm.xyz*(1.0-extinction)*v_Fog_Const_3.w,0.0,1.0);
}
vec4 multiplyRows(vec4 p,vec4 rows[4]){return vec4(dot(p,rows[0]),dot(p,rows[1]),dot(p,rows[2]),dot(p,rows[3]));}
layout(location=0) out vec4 uv;
layout(location=1) out vec3 viewVector;
layout(location=2) out vec3 localPosition;
layout(location=3) out vec3 auxiliaryVector[6];
// Uniform matrices store source columns. Light position/colour select source rows.
vec4 lightRow(int light,int row){int base=light*4;return vec4(v_Lights[base][row],v_Lights[base+1][row],v_Lights[base+2][row],v_Lights[base+3][row]);}
void main(){
    gl_Position=multiplyRows(input_position,v_WorldViewProj);gl_Position.z-=0.001;
    gl_Position.xy+=renderParameters[3].xy*gl_Position.w;
    uv=vec4(input_uv.xy,1.0,v_MipMapBias.x);localPosition=input_position.xyz;
    mat3 toTangent=transpose(mat3(input_tangent.xyz,cross(input_normal.xyz,input_tangent.xyz)*input_tangent.w,input_normal.xyz));
    viewVector=toTangent*normalize(v_LocalEyePos.xyz-input_position.xyz);
    for(int i=0;i<6;++i)auxiliaryVector[i]=v_ActiveAuxiliaryLights[i/4][i%4]!=0.0?toTangent*(lightRow(i,0).xyz-input_position.xyz):vec3(0);
}
