#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(location=0) in vec4 position;layout(location=0) out vec4 colour;void main(){gl_Position=position;colour=vec4(1,1,0,.35);}
