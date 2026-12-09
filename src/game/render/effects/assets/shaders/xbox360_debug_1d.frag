#version 460 core
// Requires the source 1D texture as width N, height 1 (including mip levels).
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(binding=23) uniform sampler2D image;
layout(location=0) in vec2 uv;layout(location=0) out vec4 colour0;void main(){colour0=texture(image,vec2(uv.x,.5));}
