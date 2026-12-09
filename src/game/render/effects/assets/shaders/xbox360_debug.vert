#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(location=0) in vec4 position;layout(location=3) in vec4 tex;layout(location=0) out vec2 uv;void main(){gl_Position=position;uv=tex.xy;}
