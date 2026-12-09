#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=1) uniform meshFBlock {
    vec4 meshF_DiffuseColour;
};
layout(location=0) out vec4 colour0;void main(){colour0=meshF_DiffuseColour;}
