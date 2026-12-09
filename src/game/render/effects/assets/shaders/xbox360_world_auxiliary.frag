#version 460 core
// auxiliarylighting[_normalmap].h::AuxiliaryLight,pixel_shader_normalmap_auxiliary_lighting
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
void alphaTest(vec4 colour){
    if(renderParameters[0].x==0.0)return;
    float a=floor(clamp(colour.a,0.0,1.0)*255.0+0.5),r=renderParameters[0].y;
    int f=int(renderParameters[0].z);
    bool pass=f==7||(f==1&&a<r)||(f==2&&a==r)||(f==3&&a<=r)||(f==4&&a>r)||(f==5&&a!=r)||(f==6&&a>=r);
    if(!pass)discard;
}
layout(location=0) in vec4 uv;
layout(location=1) in vec3 viewVector;
layout(location=2) in vec3 localPosition;
layout(location=3) in vec3 auxiliaryVector[6];
layout(location=0) out vec4 colour0;
// Uniform matrices store source columns. Light position/colour select source rows.
vec4 lightRow(int light,int row){int base=light*4;return vec4(f_Lights[base][row],f_Lights[base+1][row],f_Lights[base+2][row],f_Lights[base+3][row]);}
void main(){
    vec4 base=texture(diffuseImage,uv.xy,uv.w);
    vec3 specMap=texture(specularImage,uv.xy,uv.w).rgb;
    // The supplied source normalizes all four sampled components before xyz use.
    vec4 normalSample=normalize((texture(normalImage,uv.xy,uv.w)-0.5)*2.0);
    vec3 norm=normalSample.xyz,view=normalize(viewVector),diffuse=vec3(0),specular=vec3(0);
    for(int i=0;i<6;++i)if(f_ActiveAuxiliaryLights[i/4][i%4]!=0.0){
        vec3 delta=lightRow(i,0).xyz-localPosition;
        vec4 colour=lightRow(i,2);
        vec3 intensity=colour.rgb*vec3(1.0,0.65,0.15)/(dot(delta,delta)*2.0+colour.a);
        vec3 direction=normalize(auxiliaryVector[i]);float ndotl=dot(norm,direction);
        diffuse+=clamp(ndotl,0.0,1.0)*intensity;
        float spec=clamp(dot(2.0*ndotl*norm-direction,view),0.0,1.0);
        specular+=pow(spec,25.0)*intensity*1.75;
    }
    colour0=vec4(diffuse*base.rgb+specular*specMap,1.0);alphaTest(colour0);
}
