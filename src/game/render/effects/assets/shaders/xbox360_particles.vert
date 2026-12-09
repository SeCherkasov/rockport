#version 460 core
// Source: shader sources 4.2/particles.fx.
layout(std140,binding=0) uniform XboxparticlesVert {
    vec4 v_WorldViewProj[4];
    vec4 v_ShadowTransform[4];
    vec4 v_TextureOffset;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(location=0) in vec4 input_position;
layout(location=2) in vec4 input_colour;
layout(location=3) in vec4 input_uv;
layout(location=0) out vec4 uv;
layout(location=1) out vec4 vertexColour;
layout(location=2) out vec4 shadowProjection;
vec4 multiplyRows(vec4 p,vec4 rows[4]){return vec4(dot(p,rows[0]),dot(p,rows[1]),dot(p,rows[2]),dot(p,rows[3]));}
void main(){
    gl_Position=multiplyRows(input_position,v_WorldViewProj);
    gl_Position.xy+=renderParameters[3].xy*gl_Position.w;
    uv=input_uv+v_TextureOffset;vertexColour=input_colour;
    shadowProjection=multiplyRows(input_position,v_ShadowTransform);
}
