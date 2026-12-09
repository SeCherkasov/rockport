#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(binding=22) uniform sampler2D image;
layout(location=0) in vec2 uv;layout(location=0) out vec4 colour0;void main(){colour0=vec4(vec3(texture(image,uv).a),1);}
