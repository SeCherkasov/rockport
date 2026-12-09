#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=0) uniform boneVBlock {
    vec4 boneV_WorldViewProj[4];
    vec4 boneV_WorldView[4];
    vec4 boneV_LocalDirectionMatrix[4];
    vec4 boneV_LocalColourMatrix[4];
    vec4 boneV_BlendMatrices[64];
    vec4 boneV_LocalEyePos;
    vec4 boneV_DiffuseMin;
    vec4 boneV_DiffuseRange;
    vec4 boneV_SpecularMin;
    vec4 boneV_SpecularRange;
    vec4 boneV_EnvmapMin;
    vec4 boneV_EnvmapRange;
    vec4 boneV_SpecularPower;
    vec4 boneV_EnvmapPower;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
vec4 multiplyRows(vec4 p,vec4 r[4]){return vec4(dot(p,r[0]),dot(p,r[1]),dot(p,r[2]),dot(p,r[3]));}
layout(location=0) in vec4 position;layout(location=1) in vec4 normal;layout(location=3) in vec4 tex;layout(location=4) in vec4 weights;layout(location=5) in vec4 indices;layout(location=0) out vec4 uv;layout(location=1) out vec3 cubeCoordinate;layout(location=2) out vec4 diffuseColour;layout(location=3) out vec4 specularColour;
vec4 blend(vec4 p,int base){return vec4(dot(p,boneV_BlendMatrices[base]),dot(p,boneV_BlendMatrices[base+1]),dot(p,boneV_BlendMatrices[base+2]),dot(p,boneV_BlendMatrices[base+3]));}
vec3 colourRow(int i){return vec3(boneV_LocalColourMatrix[0][i],boneV_LocalColourMatrix[1][i],boneV_LocalColourMatrix[2][i]);}
// GLSL leaves 0^0 undefined; use the legacy exp/log result for zero specular power.
void main(){ivec3 b=ivec3(indices.xyz)*4;vec4 p=blend(position,b.x)*weights.x+blend(position,b.y)*weights.y+blend(position,b.z)*weights.z;vec3 n=vec3(dot(normal.xyz,boneV_BlendMatrices[b.x].xyz),dot(normal.xyz,boneV_BlendMatrices[b.x+1].xyz),dot(normal.xyz,boneV_BlendMatrices[b.x+2].xyz));gl_Position=multiplyRows(p,boneV_WorldViewProj);gl_Position.xy+=renderParameters[3].xy*gl_Position.w;uv=tex;vec3 view=normalize(boneV_LocalEyePos-p).xyz;float vn=max(.01,dot(view,n));diffuseColour=boneV_DiffuseMin+vn*boneV_DiffuseRange;specularColour=boneV_SpecularMin+pow(vn,boneV_SpecularPower.x)*boneV_SpecularRange;specularColour.a=2.0*(boneV_EnvmapMin.x+pow(vn,boneV_EnvmapPower.x)*boneV_EnvmapRange.x);cubeCoordinate=multiplyRows(vec4(2.0*vn*normal.xyz-view,0),boneV_WorldView).xyz;vec3 l0=boneV_LocalDirectionMatrix[0].xyz;float nl=dot(n,l0);vec3 d=clamp(nl+.3,0.0,1.0)*colourRow(0)+clamp(dot(n,boneV_LocalDirectionMatrix[1].xyz)+.3,0.0,1.0)*colourRow(1)+clamp(dot(n,boneV_LocalDirectionMatrix[2].xyz)+.3,0.0,1.0)*colourRow(2);diffuseColour.rgb*=d;float spec=boneV_SpecularPower.x==0.0?1.0:pow(clamp(dot(2.0*n*nl-l0,view),0.0,1.0),boneV_SpecularPower.x);specularColour.rgb*=spec*colourRow(0)*diffuseColour.a;}
