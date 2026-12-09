#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=0) uniform boneDepthVBlock {
    vec4 boneDepthV_WorldViewProj[4];
    vec4 boneDepthV_BlendMatrices[64];
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
vec4 multiplyRows(vec4 p,vec4 r[4]){return vec4(dot(p,r[0]),dot(p,r[1]),dot(p,r[2]),dot(p,r[3]));}
layout(location=0) in vec4 position;layout(location=3) in vec4 tex;layout(location=4) in vec4 weights;layout(location=5) in vec4 indices;layout(location=0) out vec2 uv;vec4 blend(vec4 p,int base){return vec4(dot(p,boneDepthV_BlendMatrices[base]),dot(p,boneDepthV_BlendMatrices[base+1]),dot(p,boneDepthV_BlendMatrices[base+2]),dot(p,boneDepthV_BlendMatrices[base+3]));}void main(){ivec3 b=ivec3(indices.xyz)*4;vec4 p=blend(position,b.x)*weights.x+blend(position,b.y)*weights.y+blend(position,b.z)*weights.z;gl_Position=multiplyRows(p,boneDepthV_WorldViewProj);gl_Position.xy+=renderParameters[3].xy*gl_Position.w;uv=tex.xy;}
