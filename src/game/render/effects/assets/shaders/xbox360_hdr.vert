#version 460 core
layout(location=0) in vec4 input_position;
layout(location=1) in vec4 input_uv;
layout(location=0) out vec2 uv;
void main() {
    gl_Position=input_position;
    uv=input_uv.xy;
}
