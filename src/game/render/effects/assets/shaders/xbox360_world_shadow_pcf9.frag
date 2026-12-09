// Shadow-only Xbox variant of PC shader67; other world lighting remains PC.
// world / world / p0
#version 460 core
layout(std140,binding=1) uniform FragmentMaterial {
    vec4 material_InvShadowStrength;
    vec4 material_ShadowMapBias;
    vec4 material_ShadowMapScaleX;
    vec4 material_ShadowMapScaleY;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(binding=22) uniform sampler2D image_diffuse_sampler_slot16;
layout(binding=23) uniform sampler2D image_shadow_sampler_slot17;
// shadowmap_fx_def.h::DoShadowPCFDepth9 (4.2, without E3/NO_PCF).
// coord is the existing PC texture-space projection. It equals the result of
// vertex_shadow_tex followed by GetShadowMapTexCoord in the supplied source.
// D3D9 D24 sampling compares before LINEAR filtering (DXVK D3D9
// IsShadow/BindSampler LESS_EQUAL). Native ShadowMap stores raw D24 depth.
// Keep the authored PCF ceil/outer biased step after this projected compare.
float sourceShadowCompareTexel(sampler2D image,ivec2 texel,ivec2 size,float reference){
    float depth=1.0; // Source SHADOWMAP border colour is white.
    if(all(greaterThanEqual(texel,ivec2(0)))&&all(lessThan(texel,size)))
        depth=texelFetch(image,texel,0).r;
    return step(reference,depth);
}
float sourceShadowCompareLinear(sampler2D image,vec2 uv,float reference){
    ivec2 size=textureSize(image,0);
    vec2 position=uv*vec2(size)-0.5;
    ivec2 texel=ivec2(floor(position));
    vec2 weight=fract(position);
    float a=sourceShadowCompareTexel(image,texel,size,reference);
    float b=sourceShadowCompareTexel(image,texel+ivec2(1,0),size,reference);
    float c=sourceShadowCompareTexel(image,texel+ivec2(0,1),size,reference);
    float d=sourceShadowCompareTexel(image,texel+ivec2(1,1),size,reference);
    return mix(mix(a,b,weight.x),mix(c,d,weight.x),weight.y);
}
vec4 XboxShadowPCF9(sampler2D image,vec4 coord,float ndotl){
    vec3 projected=coord.xyz/coord.w;
    float reference=projected.z+material_ShadowMapBias.x*ndotl;
    float sum=0.0;
    for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){
        vec2 offset=vec2(x,y)*0.5*vec2(material_ShadowMapScaleX.x,material_ShadowMapScaleY.x);
        float depth=ceil(-0.5+sourceShadowCompareLinear(image,projected.xy+offset,projected.z));
        sum+=step(reference,depth);
    }
    return vec4(sum/9.0);
}
layout(location=0) in vec4 texCoord0;
layout(location=1) in vec4 texCoord1;
layout(location=2) in vec4 texCoord2;
layout(location=3) in vec4 texCoord3;
layout(location=4) in vec4 texCoord4;
layout(location=5) in vec4 texCoord5;
layout(location=6) in vec4 texCoord6;
layout(location=7) in vec4 texCoord7;
layout(location=8) in vec4 diffuseColour;
layout(location=9) in vec4 specularColour;
layout(location=10) in vec4 fogCoordinate;
layout(location=0) out vec4 colour0;
layout(location=1) out vec4 colour1;
layout(location=2) out vec4 colour2;
layout(location=3) out vec4 colour3;


void main(){
vec4 sampleValue0=vec4(0);
vec4 sampleValue1=vec4(0);
vec4 sampleValue2=vec4(0);
vec4 sampleValue3=vec4(0);
vec4 sampleValue4=vec4(0);
vec4 sampleValue5=vec4(0);
vec4 sampleValue6=vec4(0);
vec4 sampleValue7=vec4(0);
vec4 vertexValue0=vec4(0);
vec4 vertexValue1=vec4(0);
vec4 work1=vec4(0);
vec4 work0=vec4(0);
vec4 fragmentColour0=vec4(0);
vec4 clipPosition=vec4(0), fogValue=vec4(0), pointValue=vec4(1), paletteAddress=vec4(0); float fragmentDepth=0;

sampleValue0=texCoord0;
sampleValue1=texCoord1;
sampleValue2=texCoord2;
sampleValue3=texCoord3;
sampleValue4=texCoord4;
sampleValue5=texCoord5;
sampleValue6=texCoord6;
sampleValue7=texCoord7;
vertexValue0=clamp(diffuseColour,vec4(0),vec4(1));vertexValue1=clamp(specularColour,vec4(0),vec4(1));
vec4 result0=XboxShadowPCF9(image_shadow_sampler_slot17,sampleValue3,texCoord4.x);
work1.xyzw=result0.xyzw;
vec4 result1=texture(image_diffuse_sampler_slot16,sampleValue0.xy);
work0.xyzw=result1.xyzw;
vec4 result2=vec4(1.0/(sampleValue3).wwww.x);
work1.w=result2.w;
vec4 result3=vec4(1.0-4.0*sampleValue3.y*work1.w);
work1.w=result3.w;
vec4 result4=clamp((work1).wwww,vec4(0),vec4(1));
work1.w=result4.w;
vec4 result5=((work1).xxxx+(work1).wwww);
work1.w=result5.w;
vec4 result6=(work0*vertexValue1);
work1.xyz=result6.xyz;
vec4 result7=clamp(((work1).wwww+(material_InvShadowStrength).xxxx),vec4(0),vec4(1));
work1.w=result7.w;
vec4 result8=(work0*vertexValue0);
work0.xyz=result8.xyz;
vec4 result9=(work1*(work1).wwww+work0);
work0.xyz=result9.xyz;
vec4 result10=((work0).wwww*(vertexValue0).wwww);
work0.w=result10.w;
vec4 result11=((vec4(0.2,5.0,2.0,0.0)).zzzz*work0+sampleValue2);
work0.xyz=result11.xyz;
vec4 result12=work0;
fragmentColour0.xyzw=result12.xyzw;
colour0=fragmentColour0;
if(renderParameters[0].x!=0){float a=floor(clamp(colour0.a,0,1)*255.0+0.5),ref=renderParameters[0].y;int f=int(renderParameters[0].z);bool pass=(f==7)||(f==1&&a<ref)||(f==2&&a==ref)||(f==3&&a<=ref)||(f==4&&a>ref)||(f==5&&a!=ref)||(f==6&&a>=ref);if(!pass)discard;}
if(renderParameters[0].w!=0){float z=fogCoordinate.x;int m=int(renderParameters[2].w);float f=m==3?(renderParameters[2].y-z)/(renderParameters[2].y-renderParameters[2].x):(m==1?exp(-renderParameters[2].z*z):(m==2?exp(-pow(renderParameters[2].z*z,2)):z));colour0.rgb=mix(renderParameters[1].rgb,colour0.rgb,clamp(f,0,1));}
}
