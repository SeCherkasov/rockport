// sky.fx::pixel_shader (4.2); replaces the three PC cloud passes as one pass.
#version 460 core
layout(std140,binding=1) uniform FragmentMaterial {vec4 material_CloudIntensity;vec4 material_Brightness;vec4 material_SkyAlphaTag;};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(binding=22) uniform sampler2D image_diffuse_sampler_slot16;
layout(binding=23) uniform sampler2D image_misc1_slot17;
layout(binding=24) uniform sampler2D image_misc2_slot18;
layout(binding=25) uniform sampler2D image_misc3_slot19;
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
    vec4 cloudA=texture(image_diffuse_sampler_slot16,texCoord0.xy,texCoord0.w);
    vec4 shifted=texture(image_diffuse_sampler_slot16,texCoord3.xy,texCoord3.w);
    vec4 capA=texture(image_misc1_slot17,texCoord1.xy,texCoord1.w);
    vec4 cloudB=texture(image_misc2_slot18,texCoord2.xy,texCoord2.w);
    vec4 capB=texture(image_misc3_slot19,texCoord1.xy,texCoord1.w);
    cloudA.a*=shifted.a*2.0;
    vec3 result=mix(texCoord4.xyz,cloudA.rgb,cloudA.a*material_CloudIntensity.x);
    result=mix(result,capA.rgb,capA.a*material_CloudIntensity.x);
    result=mix(result,cloudB.rgb,cloudB.a*material_CloudIntensity.y);
    result=mix(result,capB.rgb,capB.a*material_CloudIntensity.z);
    colour0=vec4(result*material_Brightness.x*0.5*diffuseColour.rgb,material_SkyAlphaTag.x);
    if(renderParameters[0].x!=0){float a=floor(clamp(colour0.a,0,1)*255.0+0.5),ref=renderParameters[0].y;int f=int(renderParameters[0].z);bool pass=(f==7)||(f==1&&a<ref)||(f==2&&a==ref)||(f==3&&a<=ref)||(f==4&&a>ref)||(f==5&&a!=ref)||(f==6&&a>=ref);if(!pass)discard;}
if(renderParameters[0].w!=0){float z=fogCoordinate.x;int m=int(renderParameters[2].w);float f=m==3?(renderParameters[2].y-z)/(renderParameters[2].y-renderParameters[2].x):(m==1?exp(-renderParameters[2].z*z):(m==2?exp(-pow(renderParameters[2].z*z,2)):z));colour0.rgb=mix(renderParameters[1].rgb,colour0.rgb,clamp(f,0,1));}
}
