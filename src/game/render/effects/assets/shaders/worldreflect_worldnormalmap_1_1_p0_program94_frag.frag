// worldreflect / worldnormalmap_1_1 / p0
#version 460 core
layout(std140,binding=1) uniform FragmentMaterial {
    vec4 material_SpecularColour;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(binding=22) uniform sampler2D image_diffuse_sampler_slot16;
layout(binding=23) uniform sampler2D image_reflected_sampler_slot17;
layout(binding=24) uniform sampler2D image_normal_sampler_slot18;
layout(binding=25) uniform sampler2D image_specular_sampler_slot19;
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
vec4 work0=vec4(0);
vec4 work1=vec4(0);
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
vec4 result0=texture(image_diffuse_sampler_slot16,sampleValue0.xy);
sampleValue0.xyzw=result0.xyzw;
vec4 result1=texture(image_reflected_sampler_slot17,sampleValue1.xy);
sampleValue1.xyzw=result1.xyzw;
vec4 result2=texture(image_normal_sampler_slot18,sampleValue2.xy);
sampleValue2.xyzw=result2.xyzw;
vec4 result3=texture(image_specular_sampler_slot19,sampleValue3.xy);
sampleValue3.xyzw=result3.xyzw;
vec4 result4=clamp(vec4(dot((sampleValue2*2.0-vec4(1)).xyz,(vertexValue1*2.0-vec4(1)).xyz)),vec4(0),vec4(1));
work0.xyzw=result4.xyzw;
vec4 result5=((work0).wwww*(work0).wwww);
work0.w=result5.w;
vec4 result6=((work0).wwww*(work0).wwww);
work0.w=result6.w;
vec4 result7=(sampleValue3*(work0).wwww);
work0.xyz=result7.xyz;
vec4 result8=(sampleValue0*vertexValue0);
work1.xyzw=result8.xyzw;
vec4 result9=(work0*material_SpecularColour+work1);
work0.xyz=result9.xyz;
vec4 result10=(sampleValue1*(work1).wwww);
vec4 result11=(work1).wwww;
sampleValue0.xyz=result10.xyz;
work0.w=result11.w;
vec4 result12=((sampleValue0*(material_SpecularColour).wwww+work0)*2.0);
work0.xyz=result12.xyz;
colour0=work0;
if(renderParameters[0].x!=0){float a=floor(clamp(colour0.a,0,1)*255.0+0.5),ref=renderParameters[0].y;int f=int(renderParameters[0].z);bool pass=(f==7)||(f==1&&a<ref)||(f==2&&a==ref)||(f==3&&a<=ref)||(f==4&&a>ref)||(f==5&&a!=ref)||(f==6&&a>=ref);if(!pass)discard;}
if(renderParameters[0].w!=0){float z=fogCoordinate.x;int m=int(renderParameters[2].w);float f=m==3?(renderParameters[2].y-z)/(renderParameters[2].y-renderParameters[2].x):(m==1?exp(-renderParameters[2].z*z):(m==2?exp(-pow(renderParameters[2].z*z,2)):z));colour0.rgb=mix(renderParameters[1].rgb,colour0.rgb,clamp(f,0,1));}
}
