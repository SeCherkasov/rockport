// glossywindow / world / p0
#version 460 core
layout(std140,binding=1) uniform FragmentMaterial {
    vec4 material_InvShadowStrength;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(binding=22) uniform sampler2D image_diffuse_sampler_slot16;
layout(binding=23) uniform sampler2D image_shadow_sampler_slot17;
layout(binding=24) uniform sampler2D image_reflected_sampler_slot18;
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
vec4 work3=vec4(0);
vec4 work0=vec4(0);
vec4 work2=vec4(0);
vec4 work1=vec4(0);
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
vec4 result0=vec4(1.0/(sampleValue3).wwww.x);
work3.w=result0.w;
vec4 result1=((work3).wwww*sampleValue3);
work0.xy=result1.xy;
vec4 result2=texture(image_shadow_sampler_slot17,work0.xy);
work2.xyzw=result2.xyzw;
vec4 result3=texture(image_diffuse_sampler_slot16,sampleValue0.xy);
work0.xyzw=result3.xyzw;
vec4 result4=texture(image_reflected_sampler_slot18,sampleValue1.xy);
work1.xyzw=result4.xyzw;
vec4 result5=((sampleValue3).zzzz*(work3).wwww+(-(work2).xxxx));
work1.w=result5.w;
vec4 result6=((sampleValue3).yyyy*(-(work3).wwww)+(vec4(-0.0,1.0,0.2,5.0)).zzzz);
work2.w=result6.w;
vec4 result7=mix((vec4(-0.0,1.0,0.2,5.0)).yyyy,(vec4(-0.0,1.0,0.2,5.0)).xxxx,greaterThanEqual((work1).wwww,vec4(0)));
work1.w=result7.w;
vec4 result8=((work0).wwww*sampleValue2);
work2.xyz=result8.xyz;
vec4 result9=clamp(((work2).wwww*(vec4(-0.0,1.0,0.2,5.0)).wwww),vec4(0),vec4(1));
work2.w=result9.w;
vec4 result10=(work2+work2);
work2.xyz=result10.xyz;
vec4 result11=((work1).wwww+(work2).wwww);
work1.w=result11.w;
vec4 result12=(vertexValue0*work0+work2);
work2.xyz=result12.xyz;
vec4 result13=((work1).wwww+(material_InvShadowStrength).xxxx);
work1.w=result13.w;
vec4 result14=(work0*vertexValue1);
work0.xyz=result14.xyz;
vec4 result15=(work2*(work1).wwww+work0);
work0.xyz=result15.xyz;
vec4 result16=(work0+work0);
work0.xyz=result16.xyz;
vec4 result17=(work1*(work0).wwww+work0);
work0.xyz=result17.xyz;
vec4 result18=(work0+sampleValue4);
work0.xyz=result18.xyz;
vec4 result19=work0;
fragmentColour0.xyzw=result19.xyzw;
colour0=fragmentColour0;
if(renderParameters[0].x!=0){float a=floor(clamp(colour0.a,0,1)*255.0+0.5),ref=renderParameters[0].y;int f=int(renderParameters[0].z);bool pass=(f==7)||(f==1&&a<ref)||(f==2&&a==ref)||(f==3&&a<=ref)||(f==4&&a>ref)||(f==5&&a!=ref)||(f==6&&a>=ref);if(!pass)discard;}
if(renderParameters[0].w!=0){float z=fogCoordinate.x;int m=int(renderParameters[2].w);float f=m==3?(renderParameters[2].y-z)/(renderParameters[2].y-renderParameters[2].x):(m==1?exp(-renderParameters[2].z*z):(m==2?exp(-pow(renderParameters[2].z*z,2)):z));colour0.rgb=mix(renderParameters[1].rgb,colour0.rgb,clamp(f,0,1));}
}
