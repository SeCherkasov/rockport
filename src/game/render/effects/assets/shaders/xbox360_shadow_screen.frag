#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=1) uniform screenShadowFBlock {
    vec4 screenShadowF_ShadowColour;
};
layout(location=0) out vec4 colour0;void main(){colour0=screenShadowF_ShadowColour;}
