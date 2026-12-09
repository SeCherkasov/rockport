#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=1) uniform depthFBlock {
    vec4 depthF_ShadowAlphaEnabled;
    vec4 depthF_ShadowAlphaMin;
    vec4 depthF_DiffuseMapWidth;
    vec4 depthF_DiffuseMapHeight;
};
layout(location=0) in vec2 uv;layout(location=0) out vec4 colour0;float hlslMod(float x,float y){return x-y*trunc(x/y);}void main(){float x=hlslMod(floor(uv.x*depthF_DiffuseMapWidth.x/10.0),2.0);float y=hlslMod(floor(uv.y*depthF_DiffuseMapHeight.x/10.0),2.0);colour0=vec4(vec3(hlslMod(x+y,2.0)),1);}
