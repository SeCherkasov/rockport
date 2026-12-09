#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=1) uniform depthFBlock {
    vec4 depthF_ShadowAlphaEnabled;
    vec4 depthF_ShadowAlphaMin;
    vec4 depthF_DiffuseMapWidth;
    vec4 depthF_DiffuseMapHeight;
};
layout(binding=22) uniform sampler2D diffuseImage;layout(location=0) in vec2 uv;layout(location=0) out vec4 colour0;void main(){if(depthF_ShadowAlphaEnabled.x!=0.0&&texture(diffuseImage,uv).a<=depthF_ShadowAlphaMin.x)discard;colour0=vec4(1);}
