#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(binding=22) uniform sampler2D image;layout(binding=24) uniform sampler2D alphaImage;
layout(location=0) in vec2 uv;layout(location=0) out vec4 colour0;void main(){vec4 d=texture(image,uv),a=texture(alphaImage,uv);colour0=vec4(d.rgb*a.a,a.a);}
