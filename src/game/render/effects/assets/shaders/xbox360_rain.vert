#version 460 core
// Source: shader sources 4.2/particles.fx.
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(location=0) in vec4 input_position;
layout(location=2) in vec4 input_colour;
layout(location=3) in vec4 input_uv;
layout(location=0) out vec4 uv;
layout(location=1) out vec4 vertexColour;
layout(location=2) out vec4 shadowProjection;
void main(){
    gl_Position=input_position;gl_Position.xy+=renderParameters[3].xy;gl_Position.w=1.0;
    uv=input_uv;vertexColour=input_colour;shadowProjection=input_uv;
}
