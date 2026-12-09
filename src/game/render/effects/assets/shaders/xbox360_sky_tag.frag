#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=1) uniform skyTagFBlock {
    vec4 skyTagF_Brightness;
};
layout(location=0) out vec4 colour0;void main(){colour0=vec4(skyTagF_Brightness.x);}
