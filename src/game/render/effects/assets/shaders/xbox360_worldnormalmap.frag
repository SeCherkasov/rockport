#version 460 core
// Source: shader sources 4.2/worldnormalmap.fx::ParallexMapped,pixel_shader.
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
layout(location=0) out vec4 colour0;
layout(location=0) in vec4 uv;
layout(location=1) in vec4 shadowProjection;
layout(location=2) in vec3 lightVector;
layout(location=3) in vec3 viewVector;
layout(location=4) in vec3 surfaceNormal;
layout(location=5) in vec3 fogAdd;
layout(location=6) in vec3 fogMod;
layout(location=7) in vec4 radiosity;
layout(location=8) in vec4 sunDiffuse;
layout(location=9) in vec4 reflectionProjection;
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
void main(){
    vec3 view=normalize(viewVector);vec2 tex=uv.xy;
    if(f_IsParallexMapped.x!=0.0){
        float height=texture(normalImage,tex).a*2.0;
        tex+=view.xy*(height*0.075-0.075*0.5);
    }
    vec4 base=texture(diffuseImage,tex,uv.w);
    vec3 norm=normalize((texture(normalImage,tex,uv.w).rgb-0.5)*2.0);
    vec3 specMap=texture(specularImage,tex,uv.w).rgb;
    vec3 light=normalize(lightVector);float nDotL=dot(norm,light);
    float spec=pow(clamp(dot(2.0*nDotL*norm-light,view),0.0,1.0),f_SpecularPower.x);
    float selfShadow=clamp(4.0*dot(surfaceNormal,f_LocalLightVec.xyz),0.0,1.0);
    vec3 result=(base.rgb*clamp(nDotL,0.0,1.0)*f_DiffuseColour.rgb+spec*f_SpecularColour.rgb*specMap)*selfShadow*shadowVisibility(shadowProjection,1.0);
    result=(result+base.rgb*radiosity.rgb)*f_Brightness.x;
    colour0=vec4(result*fogMod+fogAdd,base.a);alphaTest(colour0);
}
