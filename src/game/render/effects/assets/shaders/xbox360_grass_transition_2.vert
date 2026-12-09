#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=0) uniform grassVBlock {
    vec4 grassV_WorldViewProj[4];
    vec4 grassV_World[4];
    vec4 grassV_ShadowTransform[4];
    vec4 grassV_LocalEyePos;
    vec4 grassV_LocalLightVec;
    vec4 grassV_AmbientColour;
    vec4 grassV_DiffuseColour;
    vec4 grassV_GRASSHEIGHT;
    vec4 grassV_MAXSHELLS;
    vec4 grassV_LODSTART;
    vec4 grassV_DIFFUSESPACE;
    vec4 grassV_SCRUFF;
    vec4 grassV_LOWNOISESPACE;
    vec4 grassV_NOISESPACE;
    vec4 grassV_CURLTIGHTNESS;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
vec4 multiplyRows(vec4 p,vec4 r[4]){return vec4(dot(p,r[0]),dot(p,r[1]),dot(p,r[2]),dot(p,r[3]));}
layout(location=0) in vec4 position;layout(location=1) in vec4 normal;layout(location=2) in vec4 vertexColour;layout(location=3) in vec4 tex;layout(location=4) in vec4 tangent;
layout(location=0) out vec4 uv;
layout(location=1) out vec4 ambient;
layout(location=2) out vec4 diffuse;
layout(location=3) out vec4 noiseUV;
layout(location=4) out vec4 shadowProjection;
layout(location=5) out vec4 noisePosition;
layout(location=6) out vec3 normalVector;
layout(location=7) out vec3 lightVector;
layout(location=8) out vec3 viewVector;
void main(){
 const int shellIndex=2;
 vec3 view=grassV_LocalEyePos.xyz-position.xyz;
 float shellHeight=grassV_GRASSHEIGHT.x/grassV_MAXSHELLS.x*float(shellIndex);
 float shellLod=length(view)>grassV_LODSTART.x?0.0:1.0;shellHeight*=shellLod;
 vec3 viewNormal=normalize(view);float heightScale=clamp(1.0/dot(normal.xyz,viewNormal),1.0,40.0);
 vec3 p=position.xyz+heightScale*viewNormal*shellHeight;
 gl_Position=multiplyRows(vec4(p,1),grassV_WorldViewProj);gl_Position.xy+=renderParameters[3].xy*gl_Position.w;
 shadowProjection=multiplyRows(position,grassV_ShadowTransform);
 vec3 uvOffset=(normal.xyz-heightScale*viewNormal)*shellHeight;
 float scruffOffset=shellIndex>0?float(shellIndex)/grassV_MAXSHELLS.x:1.0;
 uv=vec4(grassV_DIFFUSESPACE.x*tex.xy,gl_Position.w,scruffOffset*grassV_SCRUFF.x);
 vec4 worldPosition=multiplyRows(vec4(position.xyz,1),grassV_World);
 noiseUV=vec4(worldPosition.xy*grassV_LOWNOISESPACE.x,(position.xy+uvOffset.xy)*grassV_NOISESPACE.x);
 noisePosition=vec4(grassV_CURLTIGHTNESS.x*p*grassV_NOISESPACE.x,shellLod);
 ambient=vertexColour*vec4(grassV_AmbientColour.rgb*grassV_AmbientColour.a,1);
 if(shellIndex>0)ambient=vec4(0,0,0,1);
 diffuse=clamp(dot(normal.xyz,grassV_LocalLightVec.xyz),0.0,1.0)*grassV_DiffuseColour;
 normalVector=normal.xyz;lightVector=grassV_LocalLightVec.xyz;viewVector=view;
 vec3 b=cross(normal.xyz,tangent.xyz)*tangent.w;lightVector=vec3(dot(tangent.xyz,lightVector),dot(b,lightVector),dot(normal.xyz,lightVector));viewVector=vec3(dot(tangent.xyz,view),dot(b,view),dot(normal.xyz,view));
}
