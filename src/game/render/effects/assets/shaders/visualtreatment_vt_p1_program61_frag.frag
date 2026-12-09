// visualtreatment / vt / p1
#version 460 core
layout(std140,binding=1) uniform FragmentMaterial {
    vec4 material_BlackBloomIntensity;
    vec4 material_ColourBloomIntensity;
    vec4 material_ColourBloomTint;
    vec4 material_Desaturation;
    vec4 material_LUMINANCE_VECTOR;
    vec4 material_VisualEffectBrightness;
    vec4 material_VisualEffectVignette;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(binding=22) uniform sampler2D image_samp0_slot16;
layout(binding=23) uniform sampler2D image_samp1_slot17;
layout(binding=24) uniform sampler2D image_samp2_slot18;
layout(binding=25) uniform sampler2D image_spline_sample_slot19;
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
vec4 work2=vec4(0);
vec4 work3=vec4(0);
vec4 work4=vec4(0);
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
vec4 result0=texture(image_samp1_slot17,sampleValue0.xy);
work1.xyzw=result0.xyzw;
vec4 result1=(work1).wwww;
work0.x=result1.x;
vec4 result2=(work1).xxxx;
work0.y=result2.y;
vec4 result3=texture(image_samp0_slot16,sampleValue0.xy);
work1.xyzw=result3.xyzw;
vec4 result4=texture(image_spline_sample_slot19,work0.xy);
work2.xyzw=result4.xyzw;
vec4 result5=texture(image_samp2_slot18,sampleValue0.xy);
work0.xyzw=result5.xyzw;
vec4 result6=vec4(dot(work1.xyz,material_LUMINANCE_VECTOR.xyz));
work0.x=result6.x;
vec4 result7=((work0).xxxx*(material_Desaturation).yyyy);
work0.w=result7.w;
vec4 result8=((material_Desaturation).xxxx*work1+(work0).wwww);
work3.xyz=result8.xyz;
vec4 result9=((work2).yyyy*(material_ColourBloomIntensity).xxxx);
work0.w=result9.w;
vec4 result10=((work0).wwww*material_ColourBloomTint);
work4.xyz=result10.xyz;
vec4 result11=((work2).xxxx*(material_BlackBloomIntensity).xxxx+(material_BlackBloomIntensity).yyyy);
work0.w=result11.w;
vec4 result12=(work1*work4);
work1.xyz=result12.xyz;
vec4 result13=(work3*(work0).wwww+work1);
work1.xyz=result13.xyz;
vec4 result14=((work0).yyyy*(material_VisualEffectVignette).xxxx+work1);
work1.xyz=result14.xyz;
vec4 result15=(work1*(material_VisualEffectBrightness).xxxx);
work1.xyz=result15.xyz;
vec4 result16=((work0).zzzz*work1);
work0.xyz=result16.xyz;
vec4 result17=(vec4(1.0,0.0,0.0,0.0)).xxxx;
work0.w=result17.w;
vec4 result18=work0;
fragmentColour0.xyzw=result18.xyzw;
colour0=fragmentColour0;
if(renderParameters[0].x!=0){float a=floor(clamp(colour0.a,0,1)*255.0+0.5),ref=renderParameters[0].y;int f=int(renderParameters[0].z);bool pass=(f==7)||(f==1&&a<ref)||(f==2&&a==ref)||(f==3&&a<=ref)||(f==4&&a>ref)||(f==5&&a!=ref)||(f==6&&a>=ref);if(!pass)discard;}
if(renderParameters[0].w!=0){float z=fogCoordinate.x;int m=int(renderParameters[2].w);float f=m==3?(renderParameters[2].y-z)/(renderParameters[2].y-renderParameters[2].x):(m==1?exp(-renderParameters[2].z*z):(m==2?exp(-pow(renderParameters[2].z*z,2)):z));colour0.rgb=mix(renderParameters[1].rgb,colour0.rgb,clamp(f,0,1));}
}
