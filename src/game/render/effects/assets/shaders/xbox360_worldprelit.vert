#version 460 core
// standard.fx specialization for worldprelit: its authored BASEPOLY mask
// has alpha=1 in every texel; Repeat/Clamp preserves that constant. UV1 is
// dead for this owner. Keep full-mask standard shaders for FE/FE_mask.
layout(std140,binding=0) uniform standardVBlock {
    vec4 standardV_WorldViewProj[4];
    vec4 standardV_TextureOffset;
    vec4 standardV_DiffuseColour;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
vec4 multiplyRows(vec4 p,vec4 r[4]){return vec4(dot(p,r[0]),dot(p,r[1]),dot(p,r[2]),dot(p,r[3]));}
layout(location=0) in vec4 position;layout(location=2) in vec4 vertexColour;layout(location=3) in vec4 tex;layout(location=0) out vec4 uv;layout(location=2) out vec4 diffuseColour;void main(){gl_Position=multiplyRows(position,standardV_WorldViewProj);gl_Position.xy+=renderParameters[3].xy*gl_Position.w;uv=tex+standardV_TextureOffset;diffuseColour=vertexColour*standardV_DiffuseColour;}
