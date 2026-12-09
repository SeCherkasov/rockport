#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=1) uniform waterFBlock {
    vec4 waterF_LocalEyePos;
    vec4 waterF_LightDirVec;
    vec4 waterF_vTextureOffset;
    vec4 waterF_SpecularScale;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
void alphaTest(vec4 colour){
    if(renderParameters[0].x==0.0)return;
    float a=floor(clamp(colour.a,0.0,1.0)*255.0+0.5),r=renderParameters[0].y;
    int f=int(renderParameters[0].z);
    bool pass=f==7||(f==1&&a<r)||(f==2&&a==r)||(f==3&&a<=r)||(f==4&&a>r)||(f==5&&a!=r)||(f==6&&a>=r);
    if(!pass)discard;
}
layout(binding=22) uniform sampler2D diffuseImage;layout(binding=23) uniform sampler2D waveImage;layout(binding=24) uniform sampler2D reflectionImage;
layout(location=0) in vec4 localPosition;layout(location=1) in vec2 uv;layout(location=2) in vec4 reflectionProjection;layout(location=3) in vec2 originalUv;layout(location=4) in vec3 fogAdd;layout(location=5) in vec3 fogMod;layout(location=0) out vec4 colour0;
void main(){vec4 diffuse=texture(diffuseImage,uv);vec4 n1=texture(waveImage,uv-vec2(waterF_vTextureOffset.x,0),-4.0)*2.0-1.0;vec4 n2=texture(waveImage,uv+vec2(0,waterF_vTextureOffset.y),-4.0)*2.0-1.0;n1.x=n1.w;n2.x=n2.w;vec4 normal=abs(n1)*abs(n2);vec4 foam=clamp(normal-.4,0.0,1.0);normal=normalize(normal);vec3 n=normalize(normal.yxz);vec4 view=normalize(waterF_LocalEyePos-localPosition);vec3 light=normalize(waterF_LightDirVec.xyz);float nDotL=dot(n,light);float spec=pow(clamp(dot(2.0*nDotL*n-light,view.xyz),0.0,1.0),30.0)*waterF_SpecularScale.x*.1;vec4 reflection=normalize(reflectionProjection);reflection.y=-reflection.y;reflection.xy=(reflection.xy+reflection.w)*.5;reflection.xy+=n.xy*.1;reflection=normalize(reflection);vec4 r=.2+textureProj(reflectionImage,reflection)*.4;float nDotV=dot(n,view.xyz);vec3 result=(diffuse.rgb*.5+vec3(.565,.594,.643)*.5-(nDotV-.2)*1.5)*r.rgb+spec+foam.x;colour0=vec4(result*fogMod+fogAdd,texture(diffuseImage,originalUv).a);alphaTest(colour0);}
