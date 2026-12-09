// glossywindow / world / p0
#version 460 core
layout(std140,binding=1) uniform FragmentMaterial {
    vec4 material_InvShadowStrength;
    vec4 material_ShadowMapScale;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(binding=22) uniform sampler2D image_diffuse_sampler_slot16;
layout(binding=23) uniform sampler2D image_shadow_sampler_slot17;
layout(binding=24) uniform sampler2D image_reflected_sampler_slot18;
vec4 NativeProjected2D(sampler2D image,vec4 coord,uint slot){
    vec3 projected=coord.xyz/coord.w;
    uint bit=1u<<slot;
    if((floatBitsToUint(renderParameters[3].z)&bit)==0u)
        return texture(image,projected.xy);
    float reference=isnan(projected.z)?projected.z:clamp(projected.z,0.0,1.0);
    vec2 size=vec2(textureSize(image,0));
    vec2 texel=projected.xy*size;
    float rho=max(length(dFdx(texel)),length(dFdy(texel)));
    uint filterBit=1u<<(slot+(rho>1.0?16u:0u));
    if((floatBitsToUint(renderParameters[3].w)&filterBit)==0u)
        return vec4(reference<=textureLod(image,projected.xy,0.0).r?1.0:0.0);
    // Gather order is (i0,j1), (i1,j1), (i1,j0), (i0,j0).
    vec4 visible=vec4(lessThanEqual(vec4(reference),textureGather(image,projected.xy,0)));
    vec2 weight=fract(texel-vec2(0.5));
    return vec4(mix(mix(visible.w,visible.z,weight.x),
                    mix(visible.x,visible.y,weight.x),weight.y));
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
vec4 vertexValue1=vec4(0);
vec4 vertexValue2=vec4(0);
vec4 vertexValue3=vec4(0);
vec4 vertexValue4=vec4(0);
vec4 vertexValue5=vec4(0);
vec4 vertexValue6=vec4(0);
vec4 vertexValue7=vec4(0);
vec4 work0=vec4(0);
vec4 work1=vec4(0);
vec4 work2=vec4(0);
vec4 fragmentColour0=vec4(0);
vec4 clipPosition=vec4(0), fogValue=vec4(0), pointValue=vec4(1), paletteAddress=vec4(0); float fragmentDepth=0;

vertexValue1=diffuseColour;
vertexValue2=specularColour;
vertexValue3=texCoord0;
vertexValue4=texCoord1;
vertexValue5=texCoord2;
vertexValue6=texCoord3;
vertexValue7=texCoord4;
vec4 result0=(vec4(0.0,-1.5,-0.0,1.0)).yyyy;
work0.z=result0.z;
vec4 result1=(vec4(0.0,-1.5,-0.0,1.0)).zzzz;
work0.w=result1.w;
for(int loop0=0;loop0<int(vec4(4.0,0.0,0.0,0.0).x);++loop0){
vec4 result2=(vec4(0.0,-1.5,-0.0,1.0)).yyyy;
work0.x=result2.x;
vec4 result3=(work0).wwww;
work0.y=result3.y;
for(int loop1=0;loop1<int(vec4(4.0,0.0,0.0,0.0).x);++loop1){
vec4 result4=(work0).xxxx;
work1.x=result4.x;
vec4 result5=(work0).zzzz;
work1.y=result5.y;
vec4 result6=(work1*(material_ShadowMapScale).xxxx);
work1.xy=result6.xy;
vec4 result7=(work1*(vertexValue6).wwww+vertexValue6);
work1.xy=result7.xy;
vec4 result8=vertexValue6;
work1.zw=result8.zw;
vec4 result9=NativeProjected2D(image_shadow_sampler_slot17,work1,1u);
work1.xyzw=result9.xyzw;
vec4 result10=((work0).yyyy+(work1).xxxx);
work0.y=result10.y;
vec4 result11=((work0).xxxx+(vec4(0.0,-1.5,-0.0,1.0)).wwww);
work0.x=result11.x;
}
vec4 result12=(work0).yyyy;
work0.w=result12.w;
vec4 result13=((work0).zzzz+(vec4(0.0,-1.5,-0.0,1.0)).wwww);
work0.z=result13.z;
}
vec4 result14=vec4(1.0/(vertexValue6).wwww.x);
work0.z=result14.z;
vec4 result15=((vertexValue6).yyyy*(-(work0).zzzz)+(vec4(0.2,5.0,0.0625,0.0)).xxxx);
work0.z=result15.z;
vec4 result16=clamp(((work0).zzzz*(vec4(0.2,5.0,0.0625,0.0)).yyyy),vec4(0),vec4(1));
work0.z=result16.z;
vec4 result17=((work0).wwww*(vec4(0.2,5.0,0.0625,0.0)).zzzz+(work0).zzzz);
work1.w=result17.w;
vec4 result18=texture(image_diffuse_sampler_slot16,vertexValue3.xy);
work0.xyzw=result18.xyzw;
vec4 result19=((work0).wwww*vertexValue5);
work1.xyz=result19.xyz;
vec4 result20=clamp(((work1).wwww+(material_InvShadowStrength).xxxx),vec4(0),vec4(1));
work1.w=result20.w;
vec4 result21=(work1+work1);
work2.xyz=result21.xyz;
vec4 result22=(work0*vertexValue2);
work1.xyz=result22.xyz;
vec4 result23=(vertexValue1*work0+work2);
work0.xyz=result23.xyz;
vec4 result24=(work0*(work1).wwww+work1);
work0.xyz=result24.xyz;
vec4 result25=(work0+work0);
work0.xyz=result25.xyz;
vec4 result26=texture(image_reflected_sampler_slot18,vertexValue4.xy);
work1.xyzw=result26.xyzw;
vec4 result27=(work1*(work0).wwww+work0);
work0.xyz=result27.xyz;
vec4 result28=(work0+vertexValue7);
fragmentColour0.xyz=result28.xyz;
vec4 result29=(work0).wwww;
fragmentColour0.w=result29.w;
colour0=fragmentColour0;
if(renderParameters[0].x!=0){float a=floor(clamp(colour0.a,0,1)*255.0+0.5),ref=renderParameters[0].y;int f=int(renderParameters[0].z);bool pass=(f==7)||(f==1&&a<ref)||(f==2&&a==ref)||(f==3&&a<=ref)||(f==4&&a>ref)||(f==5&&a!=ref)||(f==6&&a>=ref);if(!pass)discard;}
if(renderParameters[0].w!=0){float z=fogCoordinate.x;int m=int(renderParameters[2].w);float f=m==3?(renderParameters[2].y-z)/(renderParameters[2].y-renderParameters[2].x):(m==1?exp(-renderParameters[2].z*z):(m==2?exp(-pow(renderParameters[2].z*z,2)):z));colour0.rgb=mix(renderParameters[1].rgb,colour0.rgb,clamp(f,0,1));}
}
