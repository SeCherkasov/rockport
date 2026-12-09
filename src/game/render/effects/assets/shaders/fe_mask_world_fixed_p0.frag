// fe_mask / world_fixed / p0
#version 460 core
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(std140,binding=1) uniform SurfaceMaterial {vec4 textureFactor;vec4 texturePresent0;vec4 textureProjection0;vec4 texturePresent1;vec4 textureProjection1;};
layout(binding=22) uniform sampler2D surfaceImage;
layout(binding=23) uniform sampler2D detailImage;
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
layout(location=0) out vec4 colour;
void main(){
vec4 current=diffuseColour;vec4 temporary=vec4(0);
vec2 uv0=texCoord0.xy;if(textureProjection0.x==1)uv0/=texCoord0.z;
vec4 texel0=texturePresent0.x!=0?texture(surfaceImage,uv0):vec4(1);
vec4 layer0=(texel0*diffuseColour*2);
layer0.a=((texel0*diffuseColour)).a;
current=clamp(layer0,0,1);
vec2 uv1=texCoord1.xy;if(textureProjection1.x==1)uv1/=texCoord1.z;
vec4 texel1=texturePresent1.x!=0?texture(detailImage,uv1):vec4(1);
vec4 layer1=texel1;
layer1.a=((texel1*current)).a;
current=clamp(layer1,0,1);
colour=current;
if(renderParameters[0].x!=0){float alpha=floor(clamp(colour.a,0,1)*255+0.5),reference=renderParameters[0].y;int compare=int(renderParameters[0].z);bool visible=compare==7||(compare==1&&alpha<reference)||(compare==2&&alpha==reference)||(compare==3&&alpha<=reference)||(compare==4&&alpha>reference)||(compare==5&&alpha!=reference)||(compare==6&&alpha>=reference);if(!visible)discard;}
if(renderParameters[0].w!=0){float depth=fogCoordinate.x;int mode=int(renderParameters[2].w);float visibility=mode==3?(renderParameters[2].y-depth)/(renderParameters[2].y-renderParameters[2].x):mode==1?exp(-renderParameters[2].z*depth):mode==2?exp(-pow(renderParameters[2].z*depth,2)):depth;colour.rgb=mix(renderParameters[1].rgb,colour.rgb,clamp(visibility,0,1));}
}
