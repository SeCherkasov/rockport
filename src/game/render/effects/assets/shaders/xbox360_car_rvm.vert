#version 460 core
// car.fx::vertex_shader_rvm; pretransformed positions.
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(location=0) in vec4 input_position;
layout(location=1) in vec4 input_normal;
layout(location=2) in vec4 input_colour;
layout(location=3) in vec4 input_uv;

layout(location=0) out vec4 environmentCoordinate;
layout(location=1) out vec4 uv;
void main(){gl_Position=input_position;gl_Position.xy+=renderParameters[3].xy*gl_Position.w;environmentCoordinate=input_normal;uv=input_uv;}
