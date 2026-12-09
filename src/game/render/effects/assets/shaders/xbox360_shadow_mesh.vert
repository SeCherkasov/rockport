#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=0) uniform depthVBlock {
    vec4 depthV_WorldViewProj[4];
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
vec4 multiplyRows(vec4 p,vec4 r[4]){return vec4(dot(p,r[0]),dot(p,r[1]),dot(p,r[2]),dot(p,r[3]));}
layout(location=0) in vec4 position;void main(){gl_Position=multiplyRows(position,depthV_WorldViewProj);gl_Position.z-=.001;gl_Position.xy+=renderParameters[3].xy*gl_Position.w;}
