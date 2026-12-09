#version 460 core
// Source: shader sources 4.2/particles.fx.
layout(std140,binding=1) uniform XboxparticlesFrag {
    vec4 f_Brightness;
    vec4 f_ShadowMapBias;
    vec4 f_ShadowMapScaleX;
    vec4 f_ShadowMapScaleY;
    vec4 f_ShadowMapEnabled;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(binding=22) uniform sampler2D diffuseImage;
layout(binding=25) uniform sampler2D shadowImage;
layout(location=0) out vec4 colour0;
void alphaTest(vec4 colour){
    if(renderParameters[0].x==0.0)return;
    float a=floor(clamp(colour.a,0.0,1.0)*255.0+0.5),r=renderParameters[0].y;
    int f=int(renderParameters[0].z);
    bool pass=f==7||(f==1&&a<r)||(f==2&&a==r)||(f==3&&a<=r)||(f==4&&a>r)||(f==5&&a!=r)||(f==6&&a>=r);
    if(!pass)discard;
}
layout(location=0) in vec4 uv;
layout(location=1) in vec4 vertexColour;
layout(location=2) in vec4 shadowProjection;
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
    if(f_ShadowMapEnabled.x==0.0)return 1.0;
    vec3 p=projection.xyz/projection.w;
    float reference=p.z+f_ShadowMapBias.x*nDotL,sum=0.0;
    for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){
        vec2 offset=vec2(x,y)*0.5*vec2(f_ShadowMapScaleX.x,f_ShadowMapScaleY.x);
        sum+=step(reference,ceil(-0.5+sourceShadowCompareLinear(shadowImage,p.xy+offset,p.z)));
    }
    float fade=clamp(1.0-4.0*p.y,0.0,1.0);
    return clamp(sum/9.0+fade,0.0,1.0);
}
// HOST admission also requires the exact blend/attachment/state contract.
// This predicate proves finite source arithmetic; it does not inspect texel alpha.
bool particleAlphaZeroEligible(vec4 base){
    // Raw zero avoids accepting a nonzero subnormal solely due to comparison FTZ.
    if((floatBitsToUint(base.a)&0x7fffffffu)!=0u)return false;
    if(any(isnan(base))||any(isinf(base)))return false;
    if((floatBitsToUint(renderParameters[0].x)&0x7fffffffu)!=0u)return false;
    // Disabled PCF already costs no depth samples and is not counted as eligible.
    if(f_ShadowMapEnabled.x==0.0)return false;
    vec3 p=shadowProjection.xyz/shadowProjection.w;
    vec2 scale=vec2(f_ShadowMapScaleX.x,f_ShadowMapScaleY.x);
    float reference=p.z+f_ShadowMapBias.x*1.0;
    ivec2 size=textureSize(shadowImage,0);
    // Every authored tap then has |position|<=24576.5, safely in int32.
    // Actual host admission guarantees a finite D24/white-border source.
    return !any(isnan(p))&&!any(isinf(p))&&
        !any(isnan(scale))&&!any(isinf(scale))&&
        !isnan(reference)&&!isinf(reference)&&
        all(lessThanEqual(abs(p.xy),vec2(4.0)))&&
        all(lessThanEqual(abs(scale),vec2(4.0)))&&
        all(greaterThan(size,ivec2(0)))&&all(lessThanEqual(size,ivec2(4096)));
}
void main(){
    vec4 base=texture(diffuseImage,uv.xy)*f_Brightness.x*vertexColour;
    if(particleAlphaZeroEligible(base))colour0=base;
    else{
        float shadow=shadowVisibility(shadowProjection,1.0)*0.5+0.5;
        colour0=base*shadow;
    }
    alphaTest(colour0);
}
