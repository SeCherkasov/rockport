#version 460 core
// Source: shader sources 4.2/particles.fx.
layout(std140,binding=1) uniform XboxrainFrag {
    vec4 f_LocalCenter;
    vec4 f_BaseAlphaRef;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(binding=22) uniform sampler2D diffuseImage;
layout(binding=23) uniform sampler2D backgroundImage;
layout(binding=24) uniform sampler2D opacityImage;
layout(location=0) out vec4 colour0;
void alphaTest(vec4 colour){
    if(renderParameters[0].x==0.0)return;
    float a=floor(clamp(colour.a,0.0,1.0)*255.0+0.5),r=renderParameters[0].y;
    int f=int(renderParameters[0].z);
    bool pass=f==7||(f==1&&a<r)||(f==2&&a==r)||(f==3&&a<=r)||(f==4&&a>r)||(f==5&&a!=r)||(f==6&&a>=r);
    if(!pass)discard;
}
layout(location=0) in vec4 uv;
layout(location=1) in vec4 vertexColour;
layout(location=2) in vec4 shadowProjection;
void main(){
    vec4 distortion=texture(diffuseImage,uv.xy);
    vec2 offset=distortion.gb*f_LocalCenter.zw+f_LocalCenter.xy;
    vec4 background=texture(backgroundImage,offset);
    vec4 opacity=texture(opacityImage,vec2(f_BaseAlphaRef.y+uv.x*0.25,uv.y));
    colour0=vec4(background.rgb*opacity.g,opacity.r*f_BaseAlphaRef.x);alphaTest(colour0);
}
