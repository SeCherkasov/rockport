#version 460 core
// Source: shader sources 4.2/particles.fx.
layout(std140,binding=1) uniform XboxparticlesNoshadowFrag {
    vec4 f_Brightness;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(binding=22) uniform sampler2D diffuseImage;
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
void main(){colour0=texture(diffuseImage,uv.xy)*vertexColour*f_Brightness.x;alphaTest(colour0);}
