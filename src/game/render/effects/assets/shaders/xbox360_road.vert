#version 460 core
// Source: shader sources 4.2/worldreflect.fx::vertex_shader.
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
layout(location=0) centroid out vec4 uv;
layout(location=1) centroid out vec4 shadowProjection;
layout(location=2) centroid out vec3 lightVector;
layout(location=3) centroid out vec3 viewVector;
layout(location=4) out vec3 surfaceNormal;
layout(location=5) centroid out vec3 fogAdd;
layout(location=6) out vec3 fogMod;
layout(location=7) out vec4 radiosity;
layout(location=8) out vec4 sunDiffuse;
layout(location=9) centroid out vec4 reflectionProjection;
layout(location=10) out float ndotlValue;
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
void main(){
    vec4 p=input_position;
    gl_Position=multiplyRows(p,v_WorldViewProj);
    gl_Position.xy+=renderParameters[3].xy*gl_Position.w;
    uv=input_uv;uv.w=v_MipMapBias.x;
    shadowProjection=multiplyRows(p,v_ShadowTransform);
    surfaceNormal=input_normal.xyz;
    vec3 viewer=normalize(v_LocalEyePos.xyz-p.xyz);
    vec3 light=normalize(v_LocalLightVec.xyz);
    ndotlValue=clamp(dot(surfaceNormal,light),0.0,1.0);
    radiosity=vec4(input_colour.rgb*v_AmbientColour.rgb*v_AmbientColour.a,input_colour.a);
    sunDiffuse=ndotlValue*v_DiffuseColour;
    lightVector=light;viewVector=viewer;reflectionProjection=vec4(0);
    fog(dot(p,v_WorldView[2]),dot(light,viewer),fogAdd,fogMod);

    vec3 tangent=input_tangent.xyz;
    vec3 bitangent=cross(input_normal.xyz,tangent)*input_tangent.w;
    mat3 toTangent=transpose(mat3(tangent,bitangent,input_normal.xyz));
    lightVector=toTangent*v_LocalLightVec.xyz;
    viewVector=toTangent*viewer;

    uv.zw=p.xy*0.2;
    reflectionProjection=gl_Position;
    // world_position includes the pixel offset before reflected-screen projection.
    reflectionProjection.y=-reflectionProjection.y;
    reflectionProjection.xy=(reflectionProjection.xy+reflectionProjection.w)*0.5;
    // Source multiplies IN.colour.w twice for the road reflection mask.
    radiosity.a=input_colour.a*input_colour.a;
}
