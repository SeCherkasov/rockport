#version 460 core
// Source: shader sources 4.2/worldreflect.fx::get_road_colour,pixel_shader_wetroad.
layout(std140,binding=1) uniform XboxWorldFragment {
    vec4 f_Brightness;
    vec4 f_ShadowMapBias;
    vec4 f_ShadowMapScaleX;
    vec4 f_ShadowMapScaleY;
    vec4 f_ShadowMapEnabled;
    vec4 f_DiffuseColour;
    vec4 f_SpecularColour;
    vec4 f_SpecularPower;
    vec4 f_LocalLightVec;
    vec4 f_IsParallexMapped;
    vec4 f_MipMapBias;
    vec4 f_SurfaceReflection;
    vec4 f_RainIntensity;
    vec4 f_AmbientColour;
    vec4 f_Lights[24];
    vec4 f_ActiveAuxiliaryLights[2];
};
layout(std140,binding=38) uniform NativeRenderParameters {vec4 renderParameters[4];};
layout(binding=22) uniform sampler2D diffuseImage;
layout(binding=23) uniform sampler2D normalImage;
layout(binding=24) uniform sampler2D specularImage;
layout(binding=25) uniform sampler2D shadowImage;
layout(binding=26) uniform sampler2D reflectedImage;
layout(binding=27) uniform sampler2D rainSplashImage;
layout(location=0) out vec4 colour0;
layout(location=0) centroid in vec4 uv;
layout(location=1) centroid in vec4 shadowProjection;
layout(location=2) centroid in vec3 lightVector;
layout(location=3) centroid in vec3 viewVector;
layout(location=4) in vec3 surfaceNormal;
layout(location=5) centroid in vec3 fogAdd;
layout(location=6) in vec3 fogMod;
layout(location=7) in vec4 radiosity;
layout(location=8) in vec4 sunDiffuse;
layout(location=9) centroid in vec4 reflectionProjection;
layout(location=10) in float ndotlValue;
void alphaTest(vec4 colour){
    if(renderParameters[0].x==0.0)return;
    float a=floor(clamp(colour.a,0.0,1.0)*255.0+0.5),r=renderParameters[0].y;
    int f=int(renderParameters[0].z);
    bool pass=f==7||(f==1&&a<r)||(f==2&&a==r)||(f==3&&a<=r)||(f==4&&a>r)||(f==5&&a!=r)||(f==6&&a>=r);
    if(!pass)discard;
}
// shadowmap_fx_def.h::DoShadowPCFDepth9 and DoShadow (4.2 default).
// Projection is already texture-space: the supplied vertex_shadow_tex and
// GetShadowMapTexCoord transforms cancel each other for xy.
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

vec4 roadColour(vec3 reflected){
    vec4 base=texture(diffuseImage,uv.xy,f_MipMapBias.x);
    vec3 norm=normalize((texture(normalImage,uv.xy,f_MipMapBias.x).rgb-0.5)*2.0);
    vec3 specMap=texture(specularImage,uv.xy,f_MipMapBias.x).rgb;
    vec3 light=normalize(lightVector),view=normalize(viewVector);
    float nDotL=dot(norm,light);
    vec3 diffuse=clamp(nDotL,0.0,1.0)*f_DiffuseColour.rgb;
    vec3 spec=pow(clamp(dot(2.0*nDotL*norm-light,view),0.0,1.0),f_SpecularPower.x)*f_SpecularColour.rgb;
    vec3 result=(diffuse*base.rgb+spec*specMap)*shadowVisibility(shadowProjection,-nDotL);
    result+=base.rgb*radiosity.rgb+reflected*specMap.r;
    return vec4(result*f_Brightness.x*fogMod+fogAdd,1.0);
}
void main(){
    vec4 splash=(texture(rainSplashImage,uv.zw)+texture(rainSplashImage,uv.zw*1.5))*0.5;
    vec4 offset=reflectionProjection+vec4(splash.x*f_RainIntensity.x);
    vec3 reflected=textureProj(reflectedImage,offset).rgb;
    reflected+=vec3(5.0*(splash.y-splash.z)*f_RainIntensity.x);
    reflected*=1.0-f_RainIntensity.x*0.6;
    reflected*=f_SurfaceReflection.x*radiosity.a;
    colour0=roadColour(reflected);alphaTest(colour0);
}
