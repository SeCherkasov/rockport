#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=0) uniform volumeVBlock {
    vec4 volumeV_WorldViewProj[4];
    vec4 volumeV_LocalLightPos;
    vec4 volumeV_ShadowVolumeOffset;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
vec4 multiplyRows(vec4 p,vec4 r[4]){return vec4(dot(p,r[0]),dot(p,r[1]),dot(p,r[2]),dot(p,r[3]));}
layout(location=0) in vec4 position;layout(location=0) out vec4 colour;void main(){vec3 light=normalize(position.xyz*volumeV_LocalLightPos.w-volumeV_LocalLightPos.xyz);vec3 p=position.xyz+light*(position.w*volumeV_ShadowVolumeOffset.x);gl_Position=multiplyRows(vec4(p,1),volumeV_WorldViewProj);gl_Position.z+=.001;gl_Position.xy+=renderParameters[3].xy*gl_Position.w;colour=vec4(0,0,.2,1);}
