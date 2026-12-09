#version 460 core
// Source: Xbox shader sources 4.2; authored native GLSL implementation.
layout(std140,binding=1) uniform grassFBlock {
    vec4 grassF_MAXSHELLS;
    vec4 grassF_NOISEMIPMAPBIAS;
    vec4 grassF_DIFFUSEMIPMAPBIAS;
    vec4 grassF_LOWNOISEINTENSITY;
    vec4 grassF_SpecularPower;
    vec4 grassF_IS_PARALLEX_MAPPED;
    vec4 grassF_GRASSCOLOUR;
    vec4 grassF_LocalLightVec;
    vec4 grassF_DiffuseColour;
    vec4 grassF_SpecularColour;
    vec4 grassF_ShadowMapBias;
    vec4 grassF_ShadowMapScaleX;
    vec4 grassF_ShadowMapScaleY;
    vec4 grassF_ShadowMapEnabled;
};
layout(binding=22) uniform sampler2D diffuseImage;layout(binding=26) uniform sampler3D volumeImage;layout(binding=27) uniform sampler2D noiseImage;layout(binding=25) uniform sampler2D shadowImage;
layout(binding=23) uniform sampler2D normalImage;layout(binding=24) uniform sampler2D specularImage;layout(binding=28) uniform sampler2D opacityImage;
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(location=0) in vec4 uv;
layout(location=1) in vec4 ambient;
layout(location=2) in vec4 diffuse;
layout(location=3) in vec4 noiseUV;
layout(location=4) in vec4 shadowProjection;
layout(location=5) in vec4 noisePosition;
layout(location=6) in vec3 normalVector;
layout(location=7) in vec3 lightVector;
layout(location=8) in vec3 viewVector;
layout(location=0) out vec4 colour0;
void alphaTest(vec4 colour){
    if(renderParameters[0].x==0.0)return;
    float a=floor(clamp(colour.a,0.0,1.0)*255.0+0.5),r=renderParameters[0].y;
    int f=int(renderParameters[0].z);
    bool pass=f==7||(f==1&&a<r)||(f==2&&a==r)||(f==3&&a<=r)||(f==4&&a>r)||(f==5&&a!=r)||(f==6&&a>=r);
    if(!pass)discard;
}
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
float shadowVisibility(vec4 projection,float nDotL){
    if(grassF_ShadowMapEnabled.x==0.0)return 1.0;
    vec3 p=projection.xyz/projection.w;
    float reference=p.z+grassF_ShadowMapBias.x*nDotL,sum=0.0;
    for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){
        vec2 offset=vec2(x,y)*0.5*vec2(grassF_ShadowMapScaleX.x,grassF_ShadowMapScaleY.x);
        sum+=step(reference,ceil(-0.5+sourceShadowCompareLinear(shadowImage,p.xy+offset,p.z)));
    }
    float fade=clamp(1.0-4.0*p.y,0.0,1.0);
    return clamp(sum/9.0+fade,0.0,1.0);
}
vec4 grass(int shellIndex){
 bool maxLod=noisePosition.w>0.0;if(!maxLod&&shellIndex!=0)discard;
 vec4 noise=texture(volumeImage,noisePosition.xyz)-0.5;
 vec2 offsetUV=noiseUV.zw+uv.w*noise.xy;
 int shells=maxLod?int(grassF_MAXSHELLS.x):1;
 const float ambientShell[6]=float[6](0,.300,.275,.250,.225,.200);
 const float ambientNoise[6]=float[6](0,1,.450,.270,.220,.160);
 const float diffuseShell[6]=float[6](0,1.200,1.225,1.250,1.075,1.200);
 vec4 blendColour=vec4(grassF_GRASSCOLOUR.rgb/float(shells),grassF_GRASSCOLOUR.a);
 vec4 high=blendColour*texture(noiseImage,offsetUV,grassF_NOISEMIPMAPBIAS.x).r;
 vec4 low=blendColour*((texture(noiseImage,noiseUV.xy).g-.5)*grassF_LOWNOISEINTENSITY.x);
 vec4 base=texture(diffuseImage,uv.xy,grassF_DIFFUSEMIPMAPBIAS.x);
 vec4 resultDiffuse=diffuse*diffuseShell[shells]*base*high;
 resultDiffuse.rgb*=shadowVisibility(shadowProjection,1.0);
 vec4 resultAmbient=((ambient+high*ambientNoise[shells])*(float(shellIndex)+ambientShell[shells])+low)*base;
 vec4 result=resultAmbient+resultDiffuse;result.rgb*=2.0;result.a=grassF_GRASSCOLOUR.a;return result;
}
vec4 worldSurface(bool normalmapped){
 vec3 view=normalize(viewVector);vec2 tc=uv.xy;float bias=-1.0;
 if(normalmapped&&grassF_IS_PARALLEX_MAPPED.x!=0.0){float height=texture(normalImage,tc).a*2.0;tc+=view.xy*(height*.075-.075*.5);bias=uv.w;}
 vec4 base=texture(diffuseImage,tc,bias);vec3 n=normalmapped?normalize((texture(normalImage,tc,bias).xyz-.5)*2.0):normalize(normalVector);
 vec3 light=normalize(lightVector);float nDotL=normalmapped?dot(n,light):dot(normalVector,grassF_LocalLightVec.xyz);
 vec3 result=base.rgb*clamp(nDotL,0.0,1.0)*grassF_DiffuseColour.rgb;
 if(normalmapped){float spec=pow(clamp(dot(2.0*nDotL*n-light,view),0.0,1.0),grassF_SpecularPower.x);result+=spec*grassF_SpecularColour.rgb*texture(specularImage,tc,bias).rgb;}
 result*=clamp(4.0*dot(normalVector,grassF_LocalLightVec.xyz),0.0,1.0)*shadowVisibility(shadowProjection,1.0);result+=base.rgb*ambient.rgb;return vec4(result*2.0,base.a);
}
void main(){colour0=texture(opacityImage,uv.xy).r<=.5?worldSurface(false):grass(0);alphaTest(colour0);}
