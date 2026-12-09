// trees.fx::pixel_shader (4.2); pair with xbox360_trees.vert.
#version 460 core
layout(std140,binding=1) uniform FragmentMaterial {vec4 material_FragmentParams;};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(binding=22) uniform sampler2D image_diffuse_sampler_slot16;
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
    vec4 base=texture(image_diffuse_sampler_slot16,texCoord0.xy,texCoord0.w);
    colour0=vec4((vec3(material_FragmentParams.x)+texCoord1.xyz)*base.rgb*2.0*texCoord3.xyz+texCoord2.xyz,base.a);
    if(renderParameters[0].x!=0){float a=floor(clamp(colour0.a,0,1)*255.0+0.5),ref=renderParameters[0].y;int f=int(renderParameters[0].z);bool pass=(f==7)||(f==1&&a<ref)||(f==2&&a==ref)||(f==3&&a<=ref)||(f==4&&a>ref)||(f==5&&a!=ref)||(f==6&&a>=ref);if(!pass)discard;}
if(renderParameters[0].w!=0){float z=fogCoordinate.x;int m=int(renderParameters[2].w);float f=m==3?(renderParameters[2].y-z)/(renderParameters[2].y-renderParameters[2].x):(m==1?exp(-renderParameters[2].z*z):(m==2?exp(-pow(renderParameters[2].z*z,2)):z));colour0.rgb=mix(renderParameters[1].rgb,colour0.rgb,clamp(f,0,1));}
}
