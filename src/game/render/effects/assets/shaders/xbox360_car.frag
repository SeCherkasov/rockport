#version 460 core
// Source: shader sources 4.2/car.fx::pixel_shader (default flags).
layout(std140,binding=1) uniform XboxCarFragment {
    vec4 f_WorldViewProj[4];
    vec4 f_WorldView[4];
    vec4 f_LocalDirectionMatrix[4];
    vec4 f_LocalColourMatrix[4];
    vec4 f_ShadowTransform[4];
    vec4 f_LocalEyePos;
    vec4 f_MetallicScale;
    vec4 f_SpecularHotSpot;
    vec4 f_DiffuseMin;
    vec4 f_DiffuseRange;
    vec4 f_SpecularMin;
    vec4 f_SpecularRange;
    vec4 f_EnvmapMin;
    vec4 f_EnvmapRange;
    vec4 f_SpecularPower;
    vec4 f_EnvmapPower;
    vec4 f_ShadowColour;
    vec4 f_DoCarShadowMap;
    vec4 f_ShadowMapEnabled;
    vec4 f_ShadowMapBias;
    vec4 f_ShadowMapScaleX;
    vec4 f_ShadowMapScaleY;
    vec4 f_RVMWorldBrightness;
    vec4 f_Desaturation;
    vec4 f_Coeffs0;
    vec4 f_Coeffs1;
    vec4 f_Coeffs2;
    vec4 f_Coeffs3;
    vec4 f_CombinedBrightness;
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(binding=22) uniform sampler2D diffuseImage;
layout(binding=23) uniform samplerCube environmentImage;
layout(binding=24) uniform sampler3D volumeImage;
layout(binding=25) uniform sampler2D shadowImage;
layout(binding=26) uniform sampler2D shadowMaskImage;
layout(location=0) out vec4 colour0;
void alphaTest(vec4 colour){
    if(renderParameters[0].x==0.0)return;
    float a=floor(clamp(colour.a,0.0,1.0)*255.0+0.5),r=renderParameters[0].y;
    int f=int(renderParameters[0].z);
    bool pass=f==7||(f==1&&a<r)||(f==2&&a==r)||(f==3&&a<=r)||(f==4&&a>r)||(f==5&&a!=r)||(f==6&&a>=r);
    if(!pass)discard;
}
layout(location=0) in vec4 diffuseColour;
layout(location=1) in vec4 specularColour;
layout(location=2) in vec4 environmentCoordinate;
layout(location=3) in vec4 uv;
layout(location=4) in vec4 shadowProjection;
layout(location=5) in vec4 viewVector;
layout(location=6) in vec3 normalVector;
layout(location=7) in vec3 light0;
layout(location=8) in vec3 light1;
layout(location=9) in vec3 localPosition;
// shadowmap_fx_def.h::DoCarShadowPCFDepth9/DoCarShadow.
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
float sourceShadowCompareCached(vec2 uv,ivec2 size,ivec2 origin,vec3 row0,vec3 row1,vec3 row2){
    vec2 position=uv*vec2(size)-0.5;
    ivec2 texel=ivec2(floor(position));
    vec2 weight=fract(position);
    vec3 lower=texel.y==origin.y?row0:row1;
    vec3 upper=texel.y==origin.y?row1:row2;
    float a=texel.x==origin.x?lower.x:lower.y;
    float b=texel.x==origin.x?lower.y:lower.z;
    float c=texel.x==origin.x?upper.x:upper.y;
    float d=texel.x==origin.x?upper.y:upper.z;
    return mix(mix(a,b,weight.x),mix(c,d,weight.x),weight.y);
}
float shadowVisibility(){
    if(f_DoCarShadowMap.x==0.0||f_ShadowMapEnabled.x==0.0)return 1.0;
    vec3 p=shadowProjection.xyz/shadowProjection.w;
    float reference=p.z+f_ShadowMapBias.x,sum=0.0;
    ivec2 size=textureSize(shadowImage,0);
    ivec2 minimum=ivec2(2147483647),maximum=ivec2(-2147483647);
    bool reuse=false;
    if(all(equal(vec2(f_ShadowMapScaleX.x,f_ShadowMapScaleY.x),vec2(1.0)/vec2(size)))){
        for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){
            vec2 offset=vec2(x,y)*0.5*vec2(f_ShadowMapScaleX.x,f_ShadowMapScaleY.x);
            vec2 position=(p.xy+offset)*vec2(size)-0.5;
            ivec2 texel=ivec2(floor(position));
            minimum=min(minimum,texel);
            maximum=max(maximum,texel);
        }
        if(all(greaterThanEqual(minimum,ivec2(0)))&&all(lessThan(minimum,size-ivec2(2))))
            reuse=all(lessThanEqual(maximum,minimum+ivec2(1)));
    }
    vec3 row0=vec3(0),row1=vec3(0),row2=vec3(0);
    if(reuse){
        row0=vec3(
            step(p.z,texelFetch(shadowImage,minimum,0).r),
            step(p.z,texelFetch(shadowImage,minimum+ivec2(1,0),0).r),
            step(p.z,texelFetch(shadowImage,minimum+ivec2(2,0),0).r));
        row1=vec3(
            step(p.z,texelFetch(shadowImage,minimum+ivec2(0,1),0).r),
            step(p.z,texelFetch(shadowImage,minimum+ivec2(1,1),0).r),
            step(p.z,texelFetch(shadowImage,minimum+ivec2(2,1),0).r));
        row2=vec3(
            step(p.z,texelFetch(shadowImage,minimum+ivec2(0,2),0).r),
            step(p.z,texelFetch(shadowImage,minimum+ivec2(1,2),0).r),
            step(p.z,texelFetch(shadowImage,minimum+ivec2(2,2),0).r));
    }
    for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){
        vec2 sampleUV=p.xy+vec2(x,y)*0.5*vec2(f_ShadowMapScaleX.x,f_ShadowMapScaleY.x);
        float depth=reuse?sourceShadowCompareCached(sampleUV,size,minimum,row0,row1,row2):sourceShadowCompareLinear(shadowImage,sampleUV,p.z);
        vec3 mask=texture(shadowMaskImage,sampleUV).rgb;depth+=mask.r-max(mask.g,mask.b);
        sum+=step(reference,ceil(-0.5+depth));
    }
    return clamp(sum/9.0+clamp(1.0-4.0*p.y,0.0,1.0),0.0,1.0);
}
vec3 colourRow(int i){return vec3(f_LocalColourMatrix[0][i],f_LocalColourMatrix[1][i],f_LocalColourMatrix[2][i]);}
// The supplied car.fx.o lowers pixel powers through LOG/MUL/EXP.
// D3D9 LOG(0) is -FLT_MAX, so its exact zero-base/zero-exponent result is 1.
float sourceCarPow(float base,float exponent){
    if(base==0.0 && exponent==0.0)return 1.0;
    return pow(base,exponent);
}
void main(){
    vec4 base=texture(diffuseImage,uv.xy);
    vec3 noise=(texture(volumeImage,localPosition*20.0,-3.0).rgb-0.5)*2.0;
    float shadow=shadowVisibility();
    vec3 normal=normalize(normalVector);
    vec4 environment=texture(environmentImage,environmentCoordinate.xyz);
    vec3 environmentColour=(environment.rgb+environment.a*environment.rgb*2.0)*specularColour.a;
    vec3 view=normalize(viewVector.xyz),flake=normalize(normal+noise*viewVector.w);
    float ndotl=dot(flake,light0);
    float rdotv=clamp(dot(2.0*flake*ndotl-light0,view),0.0,1.0);
    vec3 spec=(sourceCarPow(rdotv,f_SpecularPower.x)+sourceCarPow(rdotv,f_SpecularPower.x*80.0)*shadow*f_SpecularHotSpot.x*5.0)*colourRow(0);
    vec3 result=diffuseColour.rgb*base.rgb+diffuseColour.a*spec*specularColour.rgb*shadow;
    result*=mix(f_ShadowColour.rgb,vec3(1),shadow);
    result+=diffuseColour.a*environmentColour;
    colour0=vec4(result,diffuseColour.a*base.a);alphaTest(colour0);
}
