#version 460 core
// Xbox 360 visualtreatment.fx vertex_shader_passthru: eight independently supplied UVs.
layout(location=0) in vec4 input_position;
layout(location=1) in vec4 input_tex0;
layout(location=2) in vec4 input_tex1;
layout(location=3) in vec4 input_tex2;
layout(location=4) in vec4 input_tex3;
layout(location=5) in vec4 input_tex4;
layout(location=6) in vec4 input_tex5;
layout(location=7) in vec4 input_tex6;
layout(location=8) in vec4 input_tex7;
layout(location=0) out vec4 tex01;
layout(location=1) out vec4 tex23;
layout(location=2) out vec4 tex45;
layout(location=3) out vec4 tex67;
void main() {
    gl_Position=input_position;
    tex01=vec4(input_tex0.xy,input_tex1.xy);
    tex23=vec4(input_tex2.xy,input_tex3.xy);
    tex45=vec4(input_tex4.xy,input_tex5.xy);
    tex67=vec4(input_tex6.xy,input_tex7.xy);
}
