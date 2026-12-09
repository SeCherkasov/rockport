#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=1) uniform standardFBlock {
    vec4 standardF_DiffuseColour;
    vec4 standardF_Brightness;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
void alphaTest(vec4 colour){
    if(renderParameters[0].x==0.0)return;
    float a=floor(clamp(colour.a,0.0,1.0)*255.0+0.5),r=renderParameters[0].y;
    int f=int(renderParameters[0].z);
    bool pass=f==7||(f==1&&a<r)||(f==2&&a==r)||(f==3&&a<=r)||(f==4&&a>r)||(f==5&&a!=r)||(f==6&&a>=r);
    if(!pass)discard;
}
layout(binding=22) uniform sampler2D diffuseImage;layout(binding=23) uniform sampler2D maskImage;layout(location=0) in vec4 uv;layout(location=1) in vec4 maskUv;layout(location=2) in vec4 diffuseColour;layout(location=0) out vec4 colour0;void main(){vec4 d=texture(diffuseImage,uv.xy);colour0=vec4(d.rgb*diffuseColour.rgb*standardF_Brightness.x,d.a*texture(maskImage,maskUv.xy).a*standardF_DiffuseColour.a*diffuseColour.a);alphaTest(colour0);}
