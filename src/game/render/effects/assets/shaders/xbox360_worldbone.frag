#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=1) uniform boneFBlock {
    vec4 boneF_Brightness;
    vec4 boneF_SpecMapScale;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
void alphaTest(vec4 colour){
    if(renderParameters[0].x==0.0)return;
    float a=floor(clamp(colour.a,0.0,1.0)*255.0+0.5),r=renderParameters[0].y;
    int f=int(renderParameters[0].z);
    bool pass=f==7||(f==1&&a<r)||(f==2&&a==r)||(f==3&&a<=r)||(f==4&&a>r)||(f==5&&a!=r)||(f==6&&a>=r);
    if(!pass)discard;
}
layout(binding=22) uniform sampler2D diffuseImage;layout(binding=23) uniform samplerCube cubeImage;layout(binding=24) uniform sampler2D specularImage;layout(location=0) in vec4 uv;layout(location=1) in vec3 cubeCoordinate;layout(location=2) in vec4 diffuseColour;layout(location=3) in vec4 specularColour;layout(location=0) out vec4 colour0;
// Source normal-map sample/light products do not contribute to final output.
void main(){vec4 d=texture(diffuseImage,uv.xy);vec3 rgb=diffuseColour.rgb*d.rgb+specularColour.rgb*texture(specularImage,uv.xy).rgb*boneF_SpecMapScale.x+diffuseColour.a*texture(cubeImage,cubeCoordinate).rgb*specularColour.a;colour0=vec4(rgb*boneF_Brightness.x,diffuseColour.a*d.a*2.0);alphaTest(colour0);}
