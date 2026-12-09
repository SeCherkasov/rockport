#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=1) uniform debugFBlock {
    vec4 debugF_PixelizationScale;
};
layout(binding=24) uniform sampler2D image;
layout(location=0) in vec2 uv;layout(location=0) out vec4 colour0;void main(){vec2 p=round(uv*debugF_PixelizationScale.xy)/debugF_PixelizationScale.xy;colour0=texture(image,p);}
