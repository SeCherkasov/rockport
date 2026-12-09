// worldreflect / world_reflect_shadow_2_0 / p0
#version 460 core
layout(std140,binding=1) uniform FragmentMaterial {
    vec4 material_DiffuseColour;
    vec4 material_InvShadowStrength;
    vec4 material_SpecularColour;
    vec4 material_SpecularPower;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(binding=22) uniform sampler2D image_diffuse_sampler_slot16;
layout(binding=23) uniform sampler2D image_normal_sampler_slot17;
layout(binding=24) uniform sampler2D image_specular_sampler_slot18;
layout(binding=25) uniform sampler2D image_reflected_sampler_slot19;
layout(binding=26) uniform sampler2D image_shadow_sampler_slot20;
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
vec4 work5=vec4(0);
vec4 work0=vec4(0);
vec4 work3=vec4(0);
vec4 work4=vec4(0);
vec4 work2=vec4(0);
vec4 work1=vec4(0);
vec4 work6=vec4(0);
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
vec4 result0=vec4(1.0/(sampleValue7).wwww.x);
work5.w=result0.w;
vec4 result1=((work5).wwww*sampleValue7);
work0.xy=result1.xy;
vec4 result2=texture(image_shadow_sampler_slot20,work0.xy);
work3.xyzw=result2.xyzw;
vec4 result3=texture(image_normal_sampler_slot17,sampleValue0.xy);
work4.xyzw=result3.xyzw;
vec4 result4=texture(image_specular_sampler_slot18,sampleValue0.xy);
work2.xyzw=result4.xyzw;
vec4 result5=texture(image_diffuse_sampler_slot16,sampleValue0.xy);
work1.xyzw=result5.xyzw;
vec4 result6=NativeProjected2D(image_reflected_sampler_slot19,sampleValue1,3u);
work0.xyzw=result6.xyzw;
vec4 result7=(work4+(vec4(-0.5,-0.0,1.0,0.2)).xxxx);
work4.xyz=result7.xyz;
vec4 result8=(work4+work4);
work5.xyz=result8.xyz;
vec4 result9=vec4(normalize(work5.xyz),work5.w);
work4.xyz=result9.xyz;
vec4 result10=vec4(normalize(sampleValue3.xyz),sampleValue3.w);
work5.xyz=result10.xyz;
vec4 result11=vec4(dot(work4.xyz,work5.xyz));
work6.x=result11.x;
vec4 result12=((work6).xxxx+(work6).xxxx);
work0.w=result12.w;
vec4 result13=((work0).wwww*work4+(-work5));
work4.xyz=result13.xyz;
vec4 result14=((sampleValue7).zzzz*(work5).wwww+(-(work3).xxxx));
work0.w=result14.w;
vec4 result15=vec4(normalize(sampleValue4.xyz),sampleValue4.w);
work3.xyz=result15.xyz;
vec4 result16=((sampleValue7).yyyy*(-(work5).wwww)+(vec4(-0.5,-0.0,1.0,0.2)).wwww);
work2.w=result16.w;
vec4 result17=clamp(vec4(dot(work4.xyz,work3.xyz)),vec4(0),vec4(1));
work4.x=result17.x;
vec4 result18=vec4(pow(abs((work4).xxxx.x),(material_SpecularPower).xxxx.x));
work3.w=result18.w;
vec4 result19=mix((vec4(-0.5,-0.0,1.0,0.2)).zzzz,(vec4(-0.5,-0.0,1.0,0.2)).yyyy,greaterThanEqual((work0).wwww,vec4(0)));
work0.w=result19.w;
vec4 result20=((work3).wwww*material_SpecularColour);
work3.xyz=result20.xyz;
vec4 result21=clamp(((work2).wwww*(vec4(5.0,2.0,0.0,0.0)).xxxx),vec4(0),vec4(1));
work3.w=result21.w;
vec4 result22=(work2+work2);
work2.xyz=result22.xyz;
vec4 result23=clamp((work6).xxxx,vec4(0),vec4(1));
work2.w=result23.w;
vec4 result24=(work3*work2);
work4.xyz=result24.xyz;
vec4 result25=((work0).wwww+(work3).wwww);
work0.w=result25.w;
vec4 result26=((work2).wwww*material_DiffuseColour);
work3.xyz=result26.xyz;
vec4 result27=((work0).wwww+(material_InvShadowStrength).xxxx);
work2.w=result27.w;
vec4 result28=(work1*work3+work4);
work3.xyz=result28.xyz;
vec4 result29=(work1*vertexValue0);
work1.xyz=result29.xyz;
vec4 result30=((work1).wwww*(vertexValue0).wwww);
work0.w=result30.w;
vec4 result31=(work3*(work2).wwww+work1);
work1.xyz=result31.xyz;
vec4 result32=((work2).xxxx*(work0).wwww);
work0.w=result32.w;
vec4 result33=(work0*(work0).wwww);
work0.xyz=result33.xyz;
vec4 result34=(work0*(material_SpecularColour).wwww+work1);
work0.xyz=result34.xyz;
vec4 result35=(work0*sampleValue6);
work0.xyz=result35.xyz;
vec4 result36=((vec4(5.0,2.0,0.0,0.0)).yyyy*work0+sampleValue5);
work0.xyz=result36.xyz;
vec4 result37=(vec4(-0.5,-0.0,1.0,0.2)).zzzz;
work0.w=result37.w;
vec4 result38=work0;
fragmentColour0.xyzw=result38.xyzw;
colour0=fragmentColour0;
if(renderParameters[0].x!=0){float a=floor(clamp(colour0.a,0,1)*255.0+0.5),ref=renderParameters[0].y;int f=int(renderParameters[0].z);bool pass=(f==7)||(f==1&&a<ref)||(f==2&&a==ref)||(f==3&&a<=ref)||(f==4&&a>ref)||(f==5&&a!=ref)||(f==6&&a>=ref);if(!pass)discard;}
if(renderParameters[0].w!=0){float z=fogCoordinate.x;int m=int(renderParameters[2].w);float f=m==3?(renderParameters[2].y-z)/(renderParameters[2].y-renderParameters[2].x):(m==1?exp(-renderParameters[2].z*z):(m==2?exp(-pow(renderParameters[2].z*z,2)):z));colour0.rgb=mix(renderParameters[1].rgb,colour0.rgb,clamp(f,0,1));}
}
