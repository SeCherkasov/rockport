// Authored material passes, parameter ownership and compact shader layouts.
#include "platform/render/material_assets.h"
#include <array>
namespace nfs::platform::render::assets {
namespace {
#include "material_shader_code.inc"
const VertexInput inputs0[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,false},
    {10u,0u,2u,false},
    {5u,0u,3u,false},
};
const UniformBinding uniforms0[] = {
    {"DiffuseMin",0u,0u,ScalarKind::Float,0x0u},
    {"DiffuseMin",1u,1u,ScalarKind::Float,0x0u},
    {"DiffuseMin",2u,2u,ScalarKind::Float,0x0u},
    {"DiffuseMin",3u,3u,ScalarKind::Float,0x0u},
    {"DiffuseRange",0u,4u,ScalarKind::Float,0x0u},
    {"DiffuseRange",1u,5u,ScalarKind::Float,0x0u},
    {"DiffuseRange",2u,6u,ScalarKind::Float,0x0u},
    {"DiffuseRange",3u,7u,ScalarKind::Float,0x0u},
    {"EnvmapMin",0u,8u,ScalarKind::Float,0x0u},
    {"EnvmapMin",1u,9u,ScalarKind::Float,0x0u},
    {"EnvmapMin",2u,10u,ScalarKind::Float,0x0u},
    {"EnvmapMin",3u,11u,ScalarKind::Float,0x0u},
    {"EnvmapPower",0u,12u,ScalarKind::Float,0x0u},
    {"EnvmapRange",0u,16u,ScalarKind::Float,0x0u},
    {"EnvmapRange",1u,17u,ScalarKind::Float,0x0u},
    {"EnvmapRange",2u,18u,ScalarKind::Float,0x0u},
    {"EnvmapRange",3u,19u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",0u,20u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",1u,24u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",2u,28u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",4u,21u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",5u,25u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",6u,29u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",8u,22u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",9u,26u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",10u,30u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",12u,23u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",13u,27u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",14u,31u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",0u,32u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",1u,36u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",2u,40u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",4u,33u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",5u,37u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",6u,41u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",8u,34u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",9u,38u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",10u,42u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",12u,35u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",13u,39u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",14u,43u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,44u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,45u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,46u,ScalarKind::Float,0x0u},
    {"SpecularMin",0u,48u,ScalarKind::Float,0x0u},
    {"SpecularMin",1u,49u,ScalarKind::Float,0x0u},
    {"SpecularMin",2u,50u,ScalarKind::Float,0x0u},
    {"SpecularMin",3u,51u,ScalarKind::Float,0x0u},
    {"SpecularPower",0u,52u,ScalarKind::Float,0x0u},
    {"SpecularRange",0u,56u,ScalarKind::Float,0x0u},
    {"SpecularRange",1u,57u,ScalarKind::Float,0x0u},
    {"SpecularRange",2u,58u,ScalarKind::Float,0x0u},
    {"SpecularRange",3u,59u,ScalarKind::Float,0x0u},
    {"WorldView",0u,60u,ScalarKind::Float,0x0u},
    {"WorldView",1u,64u,ScalarKind::Float,0x0u},
    {"WorldView",2u,68u,ScalarKind::Float,0x0u},
    {"WorldView",4u,61u,ScalarKind::Float,0x0u},
    {"WorldView",5u,65u,ScalarKind::Float,0x0u},
    {"WorldView",6u,69u,ScalarKind::Float,0x0u},
    {"WorldView",8u,62u,ScalarKind::Float,0x0u},
    {"WorldView",9u,66u,ScalarKind::Float,0x0u},
    {"WorldView",10u,70u,ScalarKind::Float,0x0u},
    {"WorldView",12u,63u,ScalarKind::Float,0x0u},
    {"WorldView",13u,67u,ScalarKind::Float,0x0u},
    {"WorldView",14u,71u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,72u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,76u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,80u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,84u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,73u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,77u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,81u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,85u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,74u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,78u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,82u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,86u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,75u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,79u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,83u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,87u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures1[] = {
    {17u,"diffuse_sampler",true},
    {16u,"envmap_sampler",true},
};
const VertexInput inputs2[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,false},
    {10u,0u,2u,false},
    {5u,0u,3u,false},
};
const UniformBinding uniforms2[] = {
    {"DiffuseMin",0u,0u,ScalarKind::Float,0x0u},
    {"DiffuseMin",1u,1u,ScalarKind::Float,0x0u},
    {"DiffuseMin",2u,2u,ScalarKind::Float,0x0u},
    {"DiffuseMin",3u,3u,ScalarKind::Float,0x0u},
    {"DiffuseRange",0u,4u,ScalarKind::Float,0x0u},
    {"DiffuseRange",1u,5u,ScalarKind::Float,0x0u},
    {"DiffuseRange",2u,6u,ScalarKind::Float,0x0u},
    {"DiffuseRange",3u,7u,ScalarKind::Float,0x0u},
    {"EnvmapMin",0u,8u,ScalarKind::Float,0x0u},
    {"EnvmapMin",1u,9u,ScalarKind::Float,0x0u},
    {"EnvmapMin",2u,10u,ScalarKind::Float,0x0u},
    {"EnvmapMin",3u,11u,ScalarKind::Float,0x0u},
    {"EnvmapPower",0u,12u,ScalarKind::Float,0x0u},
    {"EnvmapRange",0u,16u,ScalarKind::Float,0x0u},
    {"EnvmapRange",1u,17u,ScalarKind::Float,0x0u},
    {"EnvmapRange",2u,18u,ScalarKind::Float,0x0u},
    {"EnvmapRange",3u,19u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",0u,20u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",1u,24u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",2u,28u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",4u,21u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",5u,25u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",6u,29u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",8u,22u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",9u,26u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",10u,30u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",12u,23u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",13u,27u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",14u,31u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",0u,32u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",1u,36u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",2u,40u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",4u,33u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",5u,37u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",6u,41u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",8u,34u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",9u,38u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",10u,42u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",12u,35u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",13u,39u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",14u,43u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,44u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,45u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,46u,ScalarKind::Float,0x0u},
    {"ShadowTransform",0u,48u,ScalarKind::Float,0x0u},
    {"ShadowTransform",1u,52u,ScalarKind::Float,0x0u},
    {"ShadowTransform",2u,56u,ScalarKind::Float,0x0u},
    {"ShadowTransform",3u,60u,ScalarKind::Float,0x0u},
    {"ShadowTransform",4u,49u,ScalarKind::Float,0x0u},
    {"ShadowTransform",5u,53u,ScalarKind::Float,0x0u},
    {"ShadowTransform",6u,57u,ScalarKind::Float,0x0u},
    {"ShadowTransform",7u,61u,ScalarKind::Float,0x0u},
    {"ShadowTransform",8u,50u,ScalarKind::Float,0x0u},
    {"ShadowTransform",9u,54u,ScalarKind::Float,0x0u},
    {"ShadowTransform",10u,58u,ScalarKind::Float,0x0u},
    {"ShadowTransform",11u,62u,ScalarKind::Float,0x0u},
    {"ShadowTransform",12u,51u,ScalarKind::Float,0x0u},
    {"ShadowTransform",13u,55u,ScalarKind::Float,0x0u},
    {"ShadowTransform",14u,59u,ScalarKind::Float,0x0u},
    {"ShadowTransform",15u,63u,ScalarKind::Float,0x0u},
    {"SpecularMin",0u,64u,ScalarKind::Float,0x0u},
    {"SpecularMin",1u,65u,ScalarKind::Float,0x0u},
    {"SpecularMin",2u,66u,ScalarKind::Float,0x0u},
    {"SpecularMin",3u,67u,ScalarKind::Float,0x0u},
    {"SpecularPower",0u,68u,ScalarKind::Float,0x0u},
    {"SpecularRange",0u,72u,ScalarKind::Float,0x0u},
    {"SpecularRange",1u,73u,ScalarKind::Float,0x0u},
    {"SpecularRange",2u,74u,ScalarKind::Float,0x0u},
    {"SpecularRange",3u,75u,ScalarKind::Float,0x0u},
    {"WorldView",0u,76u,ScalarKind::Float,0x0u},
    {"WorldView",1u,80u,ScalarKind::Float,0x0u},
    {"WorldView",2u,84u,ScalarKind::Float,0x0u},
    {"WorldView",4u,77u,ScalarKind::Float,0x0u},
    {"WorldView",5u,81u,ScalarKind::Float,0x0u},
    {"WorldView",6u,85u,ScalarKind::Float,0x0u},
    {"WorldView",8u,78u,ScalarKind::Float,0x0u},
    {"WorldView",9u,82u,ScalarKind::Float,0x0u},
    {"WorldView",10u,86u,ScalarKind::Float,0x0u},
    {"WorldView",12u,79u,ScalarKind::Float,0x0u},
    {"WorldView",13u,83u,ScalarKind::Float,0x0u},
    {"WorldView",14u,87u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,88u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,92u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,96u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,100u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,89u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,93u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,97u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,101u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,90u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,94u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,98u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,102u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,91u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,95u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,99u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,103u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms3[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures3[] = {
    {16u,"diffuse_sampler",true},
    {17u,"envmap_sampler",true},
    {19u,"shadow_color_sampler",true},
    {18u,"shadow_sampler",true},
};
const UniformBinding uniforms4[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
    {"ShadowMapScale",0u,4u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures4[] = {
    {16u,"diffuse_sampler",true},
    {17u,"envmap_sampler",true},
    {19u,"shadow_color_sampler",true},
    {18u,"shadow_sampler",true},
};
const UniformBinding uniforms5[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
    {"ShadowMapScale",0u,4u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures5[] = {
    {16u,"diffuse_sampler",true},
    {17u,"envmap_sampler",true},
    {19u,"shadow_color_sampler",true},
    {18u,"shadow_sampler",true},
};
const UniformBinding uniforms6[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures6[] = {
    {16u,"diffuse_sampler",true},
    {17u,"envmap_sampler",true},
    {19u,"shadow_color_sampler",true},
    {18u,"shadow_sampler",true},
};
const UniformBinding uniforms7[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures7[] = {
    {16u,"diffuse_sampler",true},
    {17u,"envmap_sampler",true},
    {19u,"shadow_color_sampler",true},
    {18u,"shadow_sampler",true},
};
const VertexInput inputs8[] = {
    {0u,0u,0u,false},
    {5u,0u,1u,false},
};
const UniformBinding uniforms8[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0x0u},
};
const VertexInput inputs10[] = {
    {0u,0u,0u,false},
};
const UniformBinding uniforms10[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0x0u},
};
const VertexInput inputs12[] = {
    {0u,0u,0u,false},
    {10u,0u,1u,false},
    {5u,0u,2u,false},
};
const UniformBinding uniforms12[] = {
    {"TextureOffset",0u,0u,ScalarKind::Float,0x0u},
    {"TextureOffset",1u,1u,ScalarKind::Float,0x0u},
    {"TextureOffset",2u,2u,ScalarKind::Float,0x0u},
    {"TextureOffset",3u,3u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,4u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,8u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,12u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,16u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,5u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,9u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,13u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,17u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,6u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,10u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,14u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,18u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,7u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,11u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,15u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,19u,ScalarKind::Float,0x0u},
};
const VertexInput inputs14[] = {
    {0u,0u,0u,false},
    {10u,0u,1u,false},
    {5u,0u,2u,false},
    {5u,1u,3u,false},
};
const UniformBinding uniforms14[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures15[] = {
    {16u,"diffuse_sampler",true},
    {17u,"samp_mask",true},
};
const VertexInput inputs16[] = {
    {0u,0u,0u,false},
    {5u,0u,1u,false},
    {5u,1u,2u,false},
    {5u,2u,3u,false},
    {5u,3u,4u,false},
};
const UniformBinding uniforms17[] = {
    {"FilterWeights",0u,0u,ScalarKind::Float,0x0u},
    {"FilterWeights",1u,1u,ScalarKind::Float,0x0u},
    {"FilterWeights",2u,2u,ScalarKind::Float,0x0u},
    {"FilterWeights",3u,3u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures17[] = {
    {16u,"filter_sampler0",true},
};
const UniformBinding uniforms18[] = {
    {"FilterWeights",0u,0u,ScalarKind::Float,0x0u},
    {"FilterWeights",1u,1u,ScalarKind::Float,0x0u},
    {"FilterWeights",2u,2u,ScalarKind::Float,0x0u},
    {"FilterWeights",3u,3u,ScalarKind::Float,0x0u},
    {"FilterWeights",4u,4u,ScalarKind::Float,0x0u},
    {"FilterWeights",5u,5u,ScalarKind::Float,0x0u},
    {"FilterWeights",6u,6u,ScalarKind::Float,0x0u},
    {"FilterWeights",7u,7u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures18[] = {
    {16u,"filter_sampler0",true},
    {17u,"filter_sampler1",true},
};
const UniformBinding uniforms19[] = {
    {"FilterWeights",0u,0u,ScalarKind::Float,0x0u},
    {"FilterWeights",1u,1u,ScalarKind::Float,0x0u},
    {"FilterWeights",2u,2u,ScalarKind::Float,0x0u},
    {"FilterWeights",3u,3u,ScalarKind::Float,0x0u},
    {"FilterWeights",4u,4u,ScalarKind::Float,0x0u},
    {"FilterWeights",5u,5u,ScalarKind::Float,0x0u},
    {"FilterWeights",6u,6u,ScalarKind::Float,0x0u},
    {"FilterWeights",7u,7u,ScalarKind::Float,0x0u},
    {"FilterWeights",8u,8u,ScalarKind::Float,0x0u},
    {"FilterWeights",9u,9u,ScalarKind::Float,0x0u},
    {"FilterWeights",10u,10u,ScalarKind::Float,0x0u},
    {"FilterWeights",11u,11u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures19[] = {
    {16u,"filter_sampler0",true},
    {17u,"filter_sampler1",true},
    {18u,"filter_sampler2",true},
};
const UniformBinding uniforms20[] = {
    {"FilterWeights",0u,0u,ScalarKind::Float,0x0u},
    {"FilterWeights",1u,1u,ScalarKind::Float,0x0u},
    {"FilterWeights",2u,2u,ScalarKind::Float,0x0u},
    {"FilterWeights",3u,3u,ScalarKind::Float,0x0u},
    {"FilterWeights",4u,4u,ScalarKind::Float,0x0u},
    {"FilterWeights",5u,5u,ScalarKind::Float,0x0u},
    {"FilterWeights",6u,6u,ScalarKind::Float,0x0u},
    {"FilterWeights",7u,7u,ScalarKind::Float,0x0u},
    {"FilterWeights",8u,8u,ScalarKind::Float,0x0u},
    {"FilterWeights",9u,9u,ScalarKind::Float,0x0u},
    {"FilterWeights",10u,10u,ScalarKind::Float,0x0u},
    {"FilterWeights",11u,11u,ScalarKind::Float,0x0u},
    {"FilterWeights",12u,12u,ScalarKind::Float,0x0u},
    {"FilterWeights",13u,13u,ScalarKind::Float,0x0u},
    {"FilterWeights",14u,14u,ScalarKind::Float,0x0u},
    {"FilterWeights",15u,15u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures20[] = {
    {16u,"filter_sampler0",true},
    {17u,"filter_sampler1",true},
    {18u,"filter_sampler2",true},
    {19u,"filter_sampler3",true},
};
const UniformBinding uniforms21[] = {
    {"FilterWeights",0u,0u,ScalarKind::Float,0x0u},
    {"FilterWeights",1u,1u,ScalarKind::Float,0x0u},
    {"FilterWeights",2u,2u,ScalarKind::Float,0x0u},
    {"FilterWeights",3u,3u,ScalarKind::Float,0x0u},
    {"FilterWeights",4u,4u,ScalarKind::Float,0x0u},
    {"FilterWeights",5u,5u,ScalarKind::Float,0x0u},
    {"FilterWeights",6u,6u,ScalarKind::Float,0x0u},
    {"FilterWeights",7u,7u,ScalarKind::Float,0x0u},
    {"FilterWeights",8u,8u,ScalarKind::Float,0x0u},
    {"FilterWeights",9u,9u,ScalarKind::Float,0x0u},
    {"FilterWeights",10u,10u,ScalarKind::Float,0x0u},
    {"FilterWeights",11u,11u,ScalarKind::Float,0x0u},
    {"FilterWeights",12u,12u,ScalarKind::Float,0x0u},
    {"FilterWeights",13u,13u,ScalarKind::Float,0x0u},
    {"FilterWeights",14u,14u,ScalarKind::Float,0x0u},
    {"FilterWeights",15u,15u,ScalarKind::Float,0x0u},
    {"LUMINANCE_VECTOR",0u,16u,ScalarKind::Float,0x3f1ccccdu},
    {"LUMINANCE_VECTOR",1u,17u,ScalarKind::Float,0x3f03f141u},
    {"LUMINANCE_VECTOR",2u,18u,ScalarKind::Float,0x3d93a92au},
};
const TextureBinding shaderTextures21[] = {
    {16u,"filter_sampler0",true},
    {17u,"filter_sampler1",true},
    {18u,"filter_sampler2",true},
    {19u,"filter_sampler3",true},
};
const UniformBinding uniforms22[] = {
    {"FilterWeights",0u,0u,ScalarKind::Float,0x0u},
    {"FilterWeights",1u,1u,ScalarKind::Float,0x0u},
    {"FilterWeights",2u,2u,ScalarKind::Float,0x0u},
    {"FilterWeights",3u,3u,ScalarKind::Float,0x0u},
    {"FilterWeights",4u,4u,ScalarKind::Float,0x0u},
    {"FilterWeights",5u,5u,ScalarKind::Float,0x0u},
    {"FilterWeights",6u,6u,ScalarKind::Float,0x0u},
    {"FilterWeights",7u,7u,ScalarKind::Float,0x0u},
    {"FilterWeights",8u,8u,ScalarKind::Float,0x0u},
    {"FilterWeights",9u,9u,ScalarKind::Float,0x0u},
    {"FilterWeights",10u,10u,ScalarKind::Float,0x0u},
    {"FilterWeights",11u,11u,ScalarKind::Float,0x0u},
    {"FilterWeights",12u,12u,ScalarKind::Float,0x0u},
    {"FilterWeights",13u,13u,ScalarKind::Float,0x0u},
    {"FilterWeights",14u,14u,ScalarKind::Float,0x0u},
    {"FilterWeights",15u,15u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures22[] = {
    {16u,"filter_sampler0",true},
    {17u,"filter_sampler1",true},
    {18u,"filter_sampler2",true},
    {19u,"filter_sampler3",true},
};
const VertexInput inputs23[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,false},
    {10u,0u,2u,false},
    {5u,0u,3u,false},
};
const UniformBinding uniforms23[] = {
    {"AmbientColour",0u,0u,ScalarKind::Float,0x0u},
    {"AmbientColour",1u,1u,ScalarKind::Float,0x0u},
    {"AmbientColour",2u,2u,ScalarKind::Float,0x0u},
    {"AmbientColour",3u,3u,ScalarKind::Float,0x0u},
    {"DiffuseColour",0u,4u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,5u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,6u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,7u,ScalarKind::Float,0x0u},
    {"FogValue",0u,8u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",0u,12u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",1u,13u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",2u,14u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",0u,16u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",1u,17u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",2u,18u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",0u,20u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",1u,21u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",2u,22u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",0u,24u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",1u,25u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",2u,26u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",3u,27u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",0u,28u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",1u,29u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",2u,30u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,32u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,33u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,34u,ScalarKind::Float,0x0u},
    {"LocalLightVec",0u,36u,ScalarKind::Float,0x0u},
    {"LocalLightVec",1u,37u,ScalarKind::Float,0x0u},
    {"LocalLightVec",2u,38u,ScalarKind::Float,0x0u},
    {"WorldView",0u,40u,ScalarKind::Float,0x0u},
    {"WorldView",4u,41u,ScalarKind::Float,0x0u},
    {"WorldView",8u,42u,ScalarKind::Float,0x0u},
    {"WorldView",12u,43u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,44u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,48u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,52u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,56u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,45u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,49u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,53u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,57u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,46u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,50u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,54u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,58u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,47u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,51u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,55u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,59u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures24[] = {
    {16u,"diffuse_sampler",true},
    {17u,"reflected_sampler",true},
};
const VertexInput inputs25[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,false},
    {10u,0u,2u,false},
    {5u,0u,3u,false},
};
const UniformBinding uniforms25[] = {
    {"AmbientColour",0u,0u,ScalarKind::Float,0x0u},
    {"AmbientColour",1u,1u,ScalarKind::Float,0x0u},
    {"AmbientColour",2u,2u,ScalarKind::Float,0x0u},
    {"AmbientColour",3u,3u,ScalarKind::Float,0x0u},
    {"DiffuseColour",0u,4u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,5u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,6u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,7u,ScalarKind::Float,0x0u},
    {"FogValue",0u,8u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",0u,12u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",1u,13u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",2u,14u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",0u,16u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",1u,17u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",2u,18u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",0u,20u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",1u,21u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",2u,22u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",0u,24u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",1u,25u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",2u,26u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",3u,27u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",0u,28u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",1u,29u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",2u,30u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,32u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,33u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,34u,ScalarKind::Float,0x0u},
    {"LocalLightVec",0u,36u,ScalarKind::Float,0x0u},
    {"LocalLightVec",1u,37u,ScalarKind::Float,0x0u},
    {"LocalLightVec",2u,38u,ScalarKind::Float,0x0u},
    {"ShadowTransform",0u,40u,ScalarKind::Float,0x0u},
    {"ShadowTransform",1u,44u,ScalarKind::Float,0x0u},
    {"ShadowTransform",2u,48u,ScalarKind::Float,0x0u},
    {"ShadowTransform",3u,52u,ScalarKind::Float,0x0u},
    {"ShadowTransform",4u,41u,ScalarKind::Float,0x0u},
    {"ShadowTransform",5u,45u,ScalarKind::Float,0x0u},
    {"ShadowTransform",6u,49u,ScalarKind::Float,0x0u},
    {"ShadowTransform",7u,53u,ScalarKind::Float,0x0u},
    {"ShadowTransform",8u,42u,ScalarKind::Float,0x0u},
    {"ShadowTransform",9u,46u,ScalarKind::Float,0x0u},
    {"ShadowTransform",10u,50u,ScalarKind::Float,0x0u},
    {"ShadowTransform",11u,54u,ScalarKind::Float,0x0u},
    {"ShadowTransform",12u,43u,ScalarKind::Float,0x0u},
    {"ShadowTransform",13u,47u,ScalarKind::Float,0x0u},
    {"ShadowTransform",14u,51u,ScalarKind::Float,0x0u},
    {"ShadowTransform",15u,55u,ScalarKind::Float,0x0u},
    {"WorldView",0u,56u,ScalarKind::Float,0x0u},
    {"WorldView",4u,57u,ScalarKind::Float,0x0u},
    {"WorldView",8u,58u,ScalarKind::Float,0x0u},
    {"WorldView",12u,59u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,60u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,64u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,68u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,72u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,61u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,65u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,69u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,73u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,62u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,66u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,70u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,74u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,63u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,67u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,71u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,75u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms26[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures26[] = {
    {16u,"diffuse_sampler",true},
    {18u,"reflected_sampler",true},
    {17u,"shadow_sampler",true},
};
const VertexInput inputs27[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,false},
    {10u,0u,2u,false},
    {5u,0u,3u,false},
};
const UniformBinding uniforms27[] = {
    {"AmbientColour",0u,0u,ScalarKind::Float,0x0u},
    {"AmbientColour",1u,1u,ScalarKind::Float,0x0u},
    {"AmbientColour",2u,2u,ScalarKind::Float,0x0u},
    {"AmbientColour",3u,3u,ScalarKind::Float,0x0u},
    {"DiffuseColour",0u,4u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,5u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,6u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,7u,ScalarKind::Float,0x0u},
    {"FogValue",0u,8u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",0u,12u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",1u,13u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",2u,14u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",0u,16u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",1u,17u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",2u,18u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",0u,20u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",1u,21u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",2u,22u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",0u,24u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",1u,25u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",2u,26u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",3u,27u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",0u,28u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",1u,29u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",2u,30u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,32u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,33u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,34u,ScalarKind::Float,0x0u},
    {"LocalLightVec",0u,36u,ScalarKind::Float,0x0u},
    {"LocalLightVec",1u,37u,ScalarKind::Float,0x0u},
    {"LocalLightVec",2u,38u,ScalarKind::Float,0x0u},
    {"ShadowTransform",0u,40u,ScalarKind::Float,0x0u},
    {"ShadowTransform",1u,44u,ScalarKind::Float,0x0u},
    {"ShadowTransform",2u,48u,ScalarKind::Float,0x0u},
    {"ShadowTransform",3u,52u,ScalarKind::Float,0x0u},
    {"ShadowTransform",4u,41u,ScalarKind::Float,0x0u},
    {"ShadowTransform",5u,45u,ScalarKind::Float,0x0u},
    {"ShadowTransform",6u,49u,ScalarKind::Float,0x0u},
    {"ShadowTransform",7u,53u,ScalarKind::Float,0x0u},
    {"ShadowTransform",8u,42u,ScalarKind::Float,0x0u},
    {"ShadowTransform",9u,46u,ScalarKind::Float,0x0u},
    {"ShadowTransform",10u,50u,ScalarKind::Float,0x0u},
    {"ShadowTransform",11u,54u,ScalarKind::Float,0x0u},
    {"ShadowTransform",12u,43u,ScalarKind::Float,0x0u},
    {"ShadowTransform",13u,47u,ScalarKind::Float,0x0u},
    {"ShadowTransform",14u,51u,ScalarKind::Float,0x0u},
    {"ShadowTransform",15u,55u,ScalarKind::Float,0x0u},
    {"WorldView",0u,56u,ScalarKind::Float,0x0u},
    {"WorldView",4u,57u,ScalarKind::Float,0x0u},
    {"WorldView",8u,58u,ScalarKind::Float,0x0u},
    {"WorldView",12u,59u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,60u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,64u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,68u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,72u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,61u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,65u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,69u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,73u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,62u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,66u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,70u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,74u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,63u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,67u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,71u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,75u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms28[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
    {"ShadowMapScale",0u,4u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures28[] = {
    {16u,"diffuse_sampler",true},
    {18u,"reflected_sampler",true},
    {17u,"shadow_sampler",true},
};
const UniformBinding uniforms29[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
    {"ShadowMapScale",0u,4u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures29[] = {
    {16u,"diffuse_sampler",true},
    {18u,"reflected_sampler",true},
    {17u,"shadow_sampler",true},
};
const UniformBinding uniforms30[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures30[] = {
    {16u,"diffuse_sampler",true},
    {18u,"reflected_sampler",true},
    {17u,"shadow_sampler",true},
};
const UniformBinding uniforms31[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures31[] = {
    {16u,"diffuse_sampler",true},
    {18u,"reflected_sampler",true},
    {17u,"shadow_sampler",true},
};
const UniformBinding uniforms33[] = {
    {"OverBrightGreyScale",0u,0u,ScalarKind::Float,0x0u},
    {"OverBrightGreyScale",1u,1u,ScalarKind::Float,0x0u},
    {"OverBrightGreyScale",2u,2u,ScalarKind::Float,0x0u},
    {"OverBrightGreyScale",3u,3u,ScalarKind::Float,0x0u},
    {"OverBrightOffset",0u,4u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures33[] = {
    {16u,"filter_sampler0",true},
};
const VertexInput inputs34[] = {
    {0u,0u,0u,false},
    {10u,0u,1u,false},
    {5u,0u,2u,false},
};
const UniformBinding uniforms34[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures35[] = {
    {16u,"diffuse_sampler",true},
};
const VertexInput inputs36[] = {
    {0u,0u,0u,false},
    {10u,0u,1u,false},
    {5u,0u,2u,false},
};
const UniformBinding uniforms36[] = {
    {"ShadowTransform",0u,0u,ScalarKind::Float,0x0u},
    {"ShadowTransform",1u,4u,ScalarKind::Float,0x0u},
    {"ShadowTransform",2u,8u,ScalarKind::Float,0x0u},
    {"ShadowTransform",3u,12u,ScalarKind::Float,0x0u},
    {"ShadowTransform",4u,1u,ScalarKind::Float,0x0u},
    {"ShadowTransform",5u,5u,ScalarKind::Float,0x0u},
    {"ShadowTransform",6u,9u,ScalarKind::Float,0x0u},
    {"ShadowTransform",7u,13u,ScalarKind::Float,0x0u},
    {"ShadowTransform",8u,2u,ScalarKind::Float,0x0u},
    {"ShadowTransform",9u,6u,ScalarKind::Float,0x0u},
    {"ShadowTransform",10u,10u,ScalarKind::Float,0x0u},
    {"ShadowTransform",11u,14u,ScalarKind::Float,0x0u},
    {"ShadowTransform",12u,3u,ScalarKind::Float,0x0u},
    {"ShadowTransform",13u,7u,ScalarKind::Float,0x0u},
    {"ShadowTransform",14u,11u,ScalarKind::Float,0x0u},
    {"ShadowTransform",15u,15u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,16u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,20u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,24u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,28u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,17u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,21u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,25u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,29u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,18u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,22u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,26u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,30u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,19u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,23u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,27u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,31u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures37[] = {
    {16u,"diffuse_sampler",true},
    {17u,"shadow_sampler",true},
};
const TextureBinding shaderTextures38[] = {
    {16u,"diffuse_sampler",true},
    {17u,"shadow_sampler",true},
};
const VertexInput inputs39[] = {
    {0u,0u,0u,false},
    {10u,0u,1u,false},
    {5u,0u,2u,false},
};
const UniformBinding uniforms40[] = {
    {"raindropalpha",0u,0u,ScalarKind::Float,0x0u},
    {"raindropoffset",0u,4u,ScalarKind::Float,0x0u},
    {"raindropoffset",1u,5u,ScalarKind::Float,0x0u},
    {"raindropoffset",2u,6u,ScalarKind::Float,0x0u},
    {"raindropoffset",3u,7u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures40[] = {
    {16u,"samp",true},
    {17u,"sampdisplace",true},
};
const VertexInput inputs41[] = {
    {0u,0u,0u,false},
    {10u,0u,1u,false},
    {5u,0u,2u,false},
};
const TextureBinding shaderTextures42[] = {
    {16u,"samp",true},
    {17u,"samp_gainmap",true},
    {18u,"samp_gainmap",true},
};
const UniformBinding uniforms43[] = {
    {"SaturationScale",0u,0u,ScalarKind::Float,0x0u},
    {"TintColor",0u,4u,ScalarKind::Float,0x0u},
    {"TintColor",1u,5u,ScalarKind::Float,0x0u},
    {"TintColor",2u,6u,ScalarKind::Float,0x0u},
    {"TintColor",3u,7u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures43[] = {
    {16u,"samp",true},
};
const UniformBinding uniforms44[] = {
    {"TintColor",0u,0u,ScalarKind::Float,0x0u},
    {"TintColor",1u,1u,ScalarKind::Float,0x0u},
    {"TintColor",2u,2u,ScalarKind::Float,0x0u},
    {"TintColor",3u,3u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures44[] = {
    {16u,"samp",true},
    {17u,"samp_rampmap",true},
};
const UniformBinding uniforms45[] = {
    {"TintColor",0u,0u,ScalarKind::Float,0x0u},
    {"TintColor",1u,1u,ScalarKind::Float,0x0u},
    {"TintColor",2u,2u,ScalarKind::Float,0x0u},
    {"TintColor",3u,3u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures45[] = {
    {16u,"samp",true},
};
const TextureBinding shaderTextures46[] = {
    {16u,"samp",true},
    {17u,"samp_gainmap",true},
    {18u,"samp_gainmap",true},
};
const VertexInput inputs47[] = {
    {0u,0u,0u,false},
    {10u,0u,1u,false},
    {5u,0u,2u,false},
};
const UniformBinding uniforms47[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms48[] = {
    {"ShadowColor",0u,0u,ScalarKind::Float,0x0u},
    {"ShadowColor",1u,1u,ScalarKind::Float,0x0u},
    {"ShadowColor",2u,2u,ScalarKind::Float,0x0u},
    {"ShadowColor",3u,3u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures48[] = {
    {16u,"diffuse_sampler",true},
};
const VertexInput inputs49[] = {
    {0u,0u,0u,false},
};
const UniformBinding uniforms49[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0x0u},
};
const VertexInput inputs51[] = {
    {0u,0u,0u,false},
    {5u,0u,1u,false},
    {5u,1u,2u,false},
};
const UniformBinding uniforms51[] = {
    {"CloudScroll",0u,0u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",0u,4u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",1u,5u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",2u,6u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",0u,8u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",1u,9u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",2u,10u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",0u,12u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",1u,13u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",2u,14u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",0u,16u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",1u,17u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",2u,18u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",3u,19u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",0u,20u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",1u,21u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",2u,22u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,24u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,25u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,26u,ScalarKind::Float,0x0u},
    {"LocalLightVec",0u,28u,ScalarKind::Float,0x0u},
    {"LocalLightVec",1u,29u,ScalarKind::Float,0x0u},
    {"LocalLightVec",2u,30u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,32u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,36u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,40u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,44u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,33u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,37u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,41u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,45u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,34u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,38u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,42u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,46u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,35u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,39u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,43u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,47u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms52[] = {
    {"CloudIntensity",0u,0u,ScalarKind::Float,0x0u},
    {"CloudIntensity",1u,1u,ScalarKind::Float,0x0u},
    {"CloudIntensity",2u,2u,ScalarKind::Float,0x0u},
    {"CloudIntensity",3u,3u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures52[] = {
    {17u,"SKY_TEXTURE_MISC_1",true},
    {16u,"diffuse_sampler",true},
    {18u,"diffuse_sampler",true},
};
const VertexInput inputs53[] = {
    {0u,0u,0u,false},
    {5u,0u,1u,false},
    {5u,1u,2u,false},
};
const UniformBinding uniforms53[] = {
    {"CloudScroll",0u,0u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,4u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,8u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,12u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,16u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,5u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,9u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,13u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,17u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,6u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,10u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,14u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,18u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,7u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,11u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,15u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms54[] = {
    {"CloudIntensity",0u,0u,ScalarKind::Float,0x0u},
    {"CloudIntensity",1u,1u,ScalarKind::Float,0x0u},
    {"CloudIntensity",2u,2u,ScalarKind::Float,0x0u},
    {"CloudIntensity",3u,3u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures54[] = {
    {16u,"SKY_TEXTURE_MISC_2",true},
};
const UniformBinding uniforms55[] = {
    {"CloudIntensity",0u,0u,ScalarKind::Float,0x0u},
    {"CloudIntensity",1u,1u,ScalarKind::Float,0x0u},
    {"CloudIntensity",2u,2u,ScalarKind::Float,0x0u},
    {"CloudIntensity",3u,3u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures55[] = {
    {17u,"SKY_TEXTURE_MISC_3",true},
};
const VertexInput inputs56[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,false},
    {10u,0u,2u,false},
    {5u,0u,3u,false},
};
const UniformBinding uniforms56[] = {
    {"AmbientColour",0u,0u,ScalarKind::Float,0x0u},
    {"AmbientColour",1u,1u,ScalarKind::Float,0x0u},
    {"AmbientColour",2u,2u,ScalarKind::Float,0x0u},
    {"AmbientColour",3u,3u,ScalarKind::Float,0x0u},
    {"DiffuseColour",0u,4u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,5u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,6u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,7u,ScalarKind::Float,0x0u},
    {"FogValue",0u,8u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",0u,12u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",1u,13u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",2u,14u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",0u,16u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",1u,17u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",2u,18u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",0u,20u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",1u,21u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",2u,22u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",0u,24u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",1u,25u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",2u,26u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",3u,27u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",0u,28u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",1u,29u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",2u,30u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,32u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,33u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,34u,ScalarKind::Float,0x0u},
    {"LocalLightVec",0u,36u,ScalarKind::Float,0x0u},
    {"LocalLightVec",1u,37u,ScalarKind::Float,0x0u},
    {"LocalLightVec",2u,38u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,40u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,44u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,48u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,52u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,41u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,45u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,49u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,53u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,42u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,46u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,50u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,54u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,43u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,47u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,51u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,55u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures57[] = {
    {16u,"diffuse_sampler",true},
};
const VertexInput inputs58[] = {
    {0u,0u,0u,false},
    {5u,0u,1u,false},
};
const UniformBinding uniforms58[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures59[] = {
    {16u,"diffuse_sampler",true},
};
const VertexInput inputs60[] = {
    {0u,0u,0u,false},
    {5u,0u,1u,false},
};
const UniformBinding uniforms61[] = {
    {"BlackBloomIntensity",0u,0u,ScalarKind::Float,0x0u},
    {"BlackBloomIntensity",1u,1u,ScalarKind::Float,0x0u},
    {"BlackBloomIntensity",2u,2u,ScalarKind::Float,0x0u},
    {"BlackBloomIntensity",3u,3u,ScalarKind::Float,0x0u},
    {"ColourBloomIntensity",0u,4u,ScalarKind::Float,0x3e19999au},
    {"ColourBloomTint",0u,8u,ScalarKind::Float,0x3f045a1du},
    {"ColourBloomTint",1u,9u,ScalarKind::Float,0x3f4ccccdu},
    {"ColourBloomTint",2u,10u,ScalarKind::Float,0x3f666666u},
    {"ColourBloomTint",3u,11u,ScalarKind::Float,0x3f800000u},
    {"Desaturation",0u,12u,ScalarKind::Float,0x0u},
    {"Desaturation",1u,13u,ScalarKind::Float,0x0u},
    {"Desaturation",2u,14u,ScalarKind::Float,0x0u},
    {"Desaturation",3u,15u,ScalarKind::Float,0x0u},
    {"LUMINANCE_VECTOR",0u,16u,ScalarKind::Float,0x3f1ccccdu},
    {"LUMINANCE_VECTOR",1u,17u,ScalarKind::Float,0x3f03f141u},
    {"LUMINANCE_VECTOR",2u,18u,ScalarKind::Float,0x3d93a92au},
    {"VisualEffectBrightness",0u,20u,ScalarKind::Float,0x0u},
    {"VisualEffectVignette",0u,24u,ScalarKind::Float,0x3f800000u},
};
const TextureBinding shaderTextures61[] = {
    {16u,"samp0",true},
    {17u,"samp1",true},
    {18u,"samp2",true},
    {19u,"spline_sample",true},
};
const UniformBinding uniforms62[] = {
    {"BlackBloomIntensity_0",0u,0u,ScalarKind::Float,0x0u},
    {"BlackBloomIntensity_0",1u,1u,ScalarKind::Float,0x0u},
    {"BlackBloomIntensity_0",2u,2u,ScalarKind::Float,0x0u},
    {"BlackBloomIntensity_0",3u,3u,ScalarKind::Float,0x0u},
    {"BlackBloomIntensity_1",0u,4u,ScalarKind::Float,0x0u},
    {"BlackBloomIntensity_1",1u,5u,ScalarKind::Float,0x0u},
    {"BlackBloomIntensity_1",2u,6u,ScalarKind::Float,0x0u},
    {"BlackBloomIntensity_1",3u,7u,ScalarKind::Float,0x0u},
    {"Desaturation_0",0u,8u,ScalarKind::Float,0x0u},
    {"Desaturation_0",1u,9u,ScalarKind::Float,0x0u},
    {"Desaturation_0",2u,10u,ScalarKind::Float,0x0u},
    {"Desaturation_0",3u,11u,ScalarKind::Float,0x0u},
    {"Desaturation_1",0u,12u,ScalarKind::Float,0x0u},
    {"Desaturation_1",1u,13u,ScalarKind::Float,0x0u},
    {"Desaturation_1",2u,14u,ScalarKind::Float,0x0u},
    {"Desaturation_1",3u,15u,ScalarKind::Float,0x0u},
    {"LUMINANCE_VECTOR",0u,16u,ScalarKind::Float,0x3f1ccccdu},
    {"LUMINANCE_VECTOR",1u,17u,ScalarKind::Float,0x3f03f141u},
    {"LUMINANCE_VECTOR",2u,18u,ScalarKind::Float,0x3d93a92au},
};
const TextureBinding shaderTextures62[] = {
    {17u,"samp0",true},
    {16u,"samp1",true},
    {18u,"spline_sample",true},
};
const UniformBinding uniforms63[] = {
    {"ColourBloomIntensity",0u,0u,ScalarKind::Float,0x3e19999au},
    {"ColourBloomTint",0u,4u,ScalarKind::Float,0x3f045a1du},
    {"ColourBloomTint",1u,5u,ScalarKind::Float,0x3f4ccccdu},
    {"ColourBloomTint",2u,6u,ScalarKind::Float,0x3f666666u},
    {"ColourBloomTint",3u,7u,ScalarKind::Float,0x3f800000u},
};
const TextureBinding shaderTextures63[] = {
    {17u,"samp0",true},
    {16u,"samp1",true},
    {18u,"spline_sample",true},
};
const VertexInput inputs64[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,false},
    {10u,0u,2u,false},
    {5u,0u,3u,false},
};
const UniformBinding uniforms64[] = {
    {"AmbientColour",0u,0u,ScalarKind::Float,0x0u},
    {"AmbientColour",1u,1u,ScalarKind::Float,0x0u},
    {"AmbientColour",2u,2u,ScalarKind::Float,0x0u},
    {"AmbientColour",3u,3u,ScalarKind::Float,0x0u},
    {"DiffuseColour",0u,4u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,5u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,6u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,7u,ScalarKind::Float,0x0u},
    {"FogValue",0u,8u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",0u,12u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",1u,13u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",2u,14u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",0u,16u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",1u,17u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",2u,18u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",0u,20u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",1u,21u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",2u,22u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",0u,24u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",1u,25u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",2u,26u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",3u,27u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",0u,28u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",1u,29u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",2u,30u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,32u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,33u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,34u,ScalarKind::Float,0x0u},
    {"LocalLightVec",0u,36u,ScalarKind::Float,0x0u},
    {"LocalLightVec",1u,37u,ScalarKind::Float,0x0u},
    {"LocalLightVec",2u,38u,ScalarKind::Float,0x0u},
    {"TextureOffset",0u,40u,ScalarKind::Float,0x0u},
    {"TextureOffset",1u,41u,ScalarKind::Float,0x0u},
    {"TextureOffset",2u,42u,ScalarKind::Float,0x0u},
    {"TextureOffset",3u,43u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,44u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,48u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,52u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,56u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,45u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,49u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,53u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,57u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,46u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,50u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,54u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,58u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,47u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,51u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,55u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,59u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures65[] = {
    {16u,"diffuse_sampler",true},
};
const VertexInput inputs66[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,false},
    {10u,0u,2u,false},
    {5u,0u,3u,false},
};
const UniformBinding uniforms66[] = {
    {"AmbientColour",0u,0u,ScalarKind::Float,0x0u},
    {"AmbientColour",1u,1u,ScalarKind::Float,0x0u},
    {"AmbientColour",2u,2u,ScalarKind::Float,0x0u},
    {"AmbientColour",3u,3u,ScalarKind::Float,0x0u},
    {"DiffuseColour",0u,4u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,5u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,6u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,7u,ScalarKind::Float,0x0u},
    {"FogValue",0u,8u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",0u,12u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",1u,13u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",2u,14u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",0u,16u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",1u,17u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",2u,18u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",0u,20u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",1u,21u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",2u,22u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",0u,24u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",1u,25u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",2u,26u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",3u,27u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",0u,28u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",1u,29u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",2u,30u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,32u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,33u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,34u,ScalarKind::Float,0x0u},
    {"LocalLightVec",0u,36u,ScalarKind::Float,0x0u},
    {"LocalLightVec",1u,37u,ScalarKind::Float,0x0u},
    {"LocalLightVec",2u,38u,ScalarKind::Float,0x0u},
    {"ShadowTransform",0u,40u,ScalarKind::Float,0x0u},
    {"ShadowTransform",1u,44u,ScalarKind::Float,0x0u},
    {"ShadowTransform",2u,48u,ScalarKind::Float,0x0u},
    {"ShadowTransform",3u,52u,ScalarKind::Float,0x0u},
    {"ShadowTransform",4u,41u,ScalarKind::Float,0x0u},
    {"ShadowTransform",5u,45u,ScalarKind::Float,0x0u},
    {"ShadowTransform",6u,49u,ScalarKind::Float,0x0u},
    {"ShadowTransform",7u,53u,ScalarKind::Float,0x0u},
    {"ShadowTransform",8u,42u,ScalarKind::Float,0x0u},
    {"ShadowTransform",9u,46u,ScalarKind::Float,0x0u},
    {"ShadowTransform",10u,50u,ScalarKind::Float,0x0u},
    {"ShadowTransform",11u,54u,ScalarKind::Float,0x0u},
    {"ShadowTransform",12u,43u,ScalarKind::Float,0x0u},
    {"ShadowTransform",13u,47u,ScalarKind::Float,0x0u},
    {"ShadowTransform",14u,51u,ScalarKind::Float,0x0u},
    {"ShadowTransform",15u,55u,ScalarKind::Float,0x0u},
    {"TextureOffset",0u,56u,ScalarKind::Float,0x0u},
    {"TextureOffset",1u,57u,ScalarKind::Float,0x0u},
    {"TextureOffset",2u,58u,ScalarKind::Float,0x0u},
    {"TextureOffset",3u,59u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,60u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,64u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,68u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,72u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,61u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,65u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,69u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,73u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,62u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,66u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,70u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,74u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,63u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,67u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,71u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,75u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms67[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures67[] = {
    {16u,"diffuse_sampler",true},
    {17u,"shadow_sampler",true},
};
const UniformBinding uniforms68[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
    {"ShadowMapScale",0u,4u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures68[] = {
    {16u,"diffuse_sampler",true},
    {17u,"shadow_sampler",true},
};
const UniformBinding uniforms69[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
    {"ShadowMapScale",0u,4u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures69[] = {
    {16u,"diffuse_sampler",true},
    {17u,"shadow_sampler",true},
};
const UniformBinding uniforms70[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures70[] = {
    {16u,"diffuse_sampler",true},
    {17u,"shadow_sampler",true},
};
const UniformBinding uniforms71[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures71[] = {
    {16u,"diffuse_sampler",true},
    {17u,"shadow_sampler",true},
};
const VertexInput inputs72[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,false},
    {10u,0u,2u,false},
    {5u,0u,3u,false},
    {1u,0u,4u,false},
    {2u,0u,5u,false},
};
const UniformBinding uniforms72[] = {
    {"BlendMatrices",0u,0u,ScalarKind::Float,0x0u},
    {"BlendMatrices",1u,4u,ScalarKind::Float,0x0u},
    {"BlendMatrices",2u,8u,ScalarKind::Float,0x0u},
    {"BlendMatrices",3u,12u,ScalarKind::Float,0x0u},
    {"BlendMatrices",4u,1u,ScalarKind::Float,0x0u},
    {"BlendMatrices",5u,5u,ScalarKind::Float,0x0u},
    {"BlendMatrices",6u,9u,ScalarKind::Float,0x0u},
    {"BlendMatrices",7u,13u,ScalarKind::Float,0x0u},
    {"BlendMatrices",8u,2u,ScalarKind::Float,0x0u},
    {"BlendMatrices",9u,6u,ScalarKind::Float,0x0u},
    {"BlendMatrices",10u,10u,ScalarKind::Float,0x0u},
    {"BlendMatrices",11u,14u,ScalarKind::Float,0x0u},
    {"BlendMatrices",12u,3u,ScalarKind::Float,0x0u},
    {"BlendMatrices",13u,7u,ScalarKind::Float,0x0u},
    {"BlendMatrices",14u,11u,ScalarKind::Float,0x0u},
    {"BlendMatrices",15u,15u,ScalarKind::Float,0x0u},
    {"BlendMatrices",16u,16u,ScalarKind::Float,0x0u},
    {"BlendMatrices",17u,20u,ScalarKind::Float,0x0u},
    {"BlendMatrices",18u,24u,ScalarKind::Float,0x0u},
    {"BlendMatrices",19u,28u,ScalarKind::Float,0x0u},
    {"BlendMatrices",20u,17u,ScalarKind::Float,0x0u},
    {"BlendMatrices",21u,21u,ScalarKind::Float,0x0u},
    {"BlendMatrices",22u,25u,ScalarKind::Float,0x0u},
    {"BlendMatrices",23u,29u,ScalarKind::Float,0x0u},
    {"BlendMatrices",24u,18u,ScalarKind::Float,0x0u},
    {"BlendMatrices",25u,22u,ScalarKind::Float,0x0u},
    {"BlendMatrices",26u,26u,ScalarKind::Float,0x0u},
    {"BlendMatrices",27u,30u,ScalarKind::Float,0x0u},
    {"BlendMatrices",28u,19u,ScalarKind::Float,0x0u},
    {"BlendMatrices",29u,23u,ScalarKind::Float,0x0u},
    {"BlendMatrices",30u,27u,ScalarKind::Float,0x0u},
    {"BlendMatrices",31u,31u,ScalarKind::Float,0x0u},
    {"BlendMatrices",32u,32u,ScalarKind::Float,0x0u},
    {"BlendMatrices",33u,36u,ScalarKind::Float,0x0u},
    {"BlendMatrices",34u,40u,ScalarKind::Float,0x0u},
    {"BlendMatrices",35u,44u,ScalarKind::Float,0x0u},
    {"BlendMatrices",36u,33u,ScalarKind::Float,0x0u},
    {"BlendMatrices",37u,37u,ScalarKind::Float,0x0u},
    {"BlendMatrices",38u,41u,ScalarKind::Float,0x0u},
    {"BlendMatrices",39u,45u,ScalarKind::Float,0x0u},
    {"BlendMatrices",40u,34u,ScalarKind::Float,0x0u},
    {"BlendMatrices",41u,38u,ScalarKind::Float,0x0u},
    {"BlendMatrices",42u,42u,ScalarKind::Float,0x0u},
    {"BlendMatrices",43u,46u,ScalarKind::Float,0x0u},
    {"BlendMatrices",44u,35u,ScalarKind::Float,0x0u},
    {"BlendMatrices",45u,39u,ScalarKind::Float,0x0u},
    {"BlendMatrices",46u,43u,ScalarKind::Float,0x0u},
    {"BlendMatrices",47u,47u,ScalarKind::Float,0x0u},
    {"BlendMatrices",48u,48u,ScalarKind::Float,0x0u},
    {"BlendMatrices",49u,52u,ScalarKind::Float,0x0u},
    {"BlendMatrices",50u,56u,ScalarKind::Float,0x0u},
    {"BlendMatrices",51u,60u,ScalarKind::Float,0x0u},
    {"BlendMatrices",52u,49u,ScalarKind::Float,0x0u},
    {"BlendMatrices",53u,53u,ScalarKind::Float,0x0u},
    {"BlendMatrices",54u,57u,ScalarKind::Float,0x0u},
    {"BlendMatrices",55u,61u,ScalarKind::Float,0x0u},
    {"BlendMatrices",56u,50u,ScalarKind::Float,0x0u},
    {"BlendMatrices",57u,54u,ScalarKind::Float,0x0u},
    {"BlendMatrices",58u,58u,ScalarKind::Float,0x0u},
    {"BlendMatrices",59u,62u,ScalarKind::Float,0x0u},
    {"BlendMatrices",60u,51u,ScalarKind::Float,0x0u},
    {"BlendMatrices",61u,55u,ScalarKind::Float,0x0u},
    {"BlendMatrices",62u,59u,ScalarKind::Float,0x0u},
    {"BlendMatrices",63u,63u,ScalarKind::Float,0x0u},
    {"BlendMatrices",64u,64u,ScalarKind::Float,0x0u},
    {"BlendMatrices",65u,68u,ScalarKind::Float,0x0u},
    {"BlendMatrices",66u,72u,ScalarKind::Float,0x0u},
    {"BlendMatrices",67u,76u,ScalarKind::Float,0x0u},
    {"BlendMatrices",68u,65u,ScalarKind::Float,0x0u},
    {"BlendMatrices",69u,69u,ScalarKind::Float,0x0u},
    {"BlendMatrices",70u,73u,ScalarKind::Float,0x0u},
    {"BlendMatrices",71u,77u,ScalarKind::Float,0x0u},
    {"BlendMatrices",72u,66u,ScalarKind::Float,0x0u},
    {"BlendMatrices",73u,70u,ScalarKind::Float,0x0u},
    {"BlendMatrices",74u,74u,ScalarKind::Float,0x0u},
    {"BlendMatrices",75u,78u,ScalarKind::Float,0x0u},
    {"BlendMatrices",76u,67u,ScalarKind::Float,0x0u},
    {"BlendMatrices",77u,71u,ScalarKind::Float,0x0u},
    {"BlendMatrices",78u,75u,ScalarKind::Float,0x0u},
    {"BlendMatrices",79u,79u,ScalarKind::Float,0x0u},
    {"BlendMatrices",80u,80u,ScalarKind::Float,0x0u},
    {"BlendMatrices",81u,84u,ScalarKind::Float,0x0u},
    {"BlendMatrices",82u,88u,ScalarKind::Float,0x0u},
    {"BlendMatrices",83u,92u,ScalarKind::Float,0x0u},
    {"BlendMatrices",84u,81u,ScalarKind::Float,0x0u},
    {"BlendMatrices",85u,85u,ScalarKind::Float,0x0u},
    {"BlendMatrices",86u,89u,ScalarKind::Float,0x0u},
    {"BlendMatrices",87u,93u,ScalarKind::Float,0x0u},
    {"BlendMatrices",88u,82u,ScalarKind::Float,0x0u},
    {"BlendMatrices",89u,86u,ScalarKind::Float,0x0u},
    {"BlendMatrices",90u,90u,ScalarKind::Float,0x0u},
    {"BlendMatrices",91u,94u,ScalarKind::Float,0x0u},
    {"BlendMatrices",92u,83u,ScalarKind::Float,0x0u},
    {"BlendMatrices",93u,87u,ScalarKind::Float,0x0u},
    {"BlendMatrices",94u,91u,ScalarKind::Float,0x0u},
    {"BlendMatrices",95u,95u,ScalarKind::Float,0x0u},
    {"BlendMatrices",96u,96u,ScalarKind::Float,0x0u},
    {"BlendMatrices",97u,100u,ScalarKind::Float,0x0u},
    {"BlendMatrices",98u,104u,ScalarKind::Float,0x0u},
    {"BlendMatrices",99u,108u,ScalarKind::Float,0x0u},
    {"BlendMatrices",100u,97u,ScalarKind::Float,0x0u},
    {"BlendMatrices",101u,101u,ScalarKind::Float,0x0u},
    {"BlendMatrices",102u,105u,ScalarKind::Float,0x0u},
    {"BlendMatrices",103u,109u,ScalarKind::Float,0x0u},
    {"BlendMatrices",104u,98u,ScalarKind::Float,0x0u},
    {"BlendMatrices",105u,102u,ScalarKind::Float,0x0u},
    {"BlendMatrices",106u,106u,ScalarKind::Float,0x0u},
    {"BlendMatrices",107u,110u,ScalarKind::Float,0x0u},
    {"BlendMatrices",108u,99u,ScalarKind::Float,0x0u},
    {"BlendMatrices",109u,103u,ScalarKind::Float,0x0u},
    {"BlendMatrices",110u,107u,ScalarKind::Float,0x0u},
    {"BlendMatrices",111u,111u,ScalarKind::Float,0x0u},
    {"BlendMatrices",112u,112u,ScalarKind::Float,0x0u},
    {"BlendMatrices",113u,116u,ScalarKind::Float,0x0u},
    {"BlendMatrices",114u,120u,ScalarKind::Float,0x0u},
    {"BlendMatrices",115u,124u,ScalarKind::Float,0x0u},
    {"BlendMatrices",116u,113u,ScalarKind::Float,0x0u},
    {"BlendMatrices",117u,117u,ScalarKind::Float,0x0u},
    {"BlendMatrices",118u,121u,ScalarKind::Float,0x0u},
    {"BlendMatrices",119u,125u,ScalarKind::Float,0x0u},
    {"BlendMatrices",120u,114u,ScalarKind::Float,0x0u},
    {"BlendMatrices",121u,118u,ScalarKind::Float,0x0u},
    {"BlendMatrices",122u,122u,ScalarKind::Float,0x0u},
    {"BlendMatrices",123u,126u,ScalarKind::Float,0x0u},
    {"BlendMatrices",124u,115u,ScalarKind::Float,0x0u},
    {"BlendMatrices",125u,119u,ScalarKind::Float,0x0u},
    {"BlendMatrices",126u,123u,ScalarKind::Float,0x0u},
    {"BlendMatrices",127u,127u,ScalarKind::Float,0x0u},
    {"BlendMatrices",128u,128u,ScalarKind::Float,0x0u},
    {"BlendMatrices",129u,132u,ScalarKind::Float,0x0u},
    {"BlendMatrices",130u,136u,ScalarKind::Float,0x0u},
    {"BlendMatrices",131u,140u,ScalarKind::Float,0x0u},
    {"BlendMatrices",132u,129u,ScalarKind::Float,0x0u},
    {"BlendMatrices",133u,133u,ScalarKind::Float,0x0u},
    {"BlendMatrices",134u,137u,ScalarKind::Float,0x0u},
    {"BlendMatrices",135u,141u,ScalarKind::Float,0x0u},
    {"BlendMatrices",136u,130u,ScalarKind::Float,0x0u},
    {"BlendMatrices",137u,134u,ScalarKind::Float,0x0u},
    {"BlendMatrices",138u,138u,ScalarKind::Float,0x0u},
    {"BlendMatrices",139u,142u,ScalarKind::Float,0x0u},
    {"BlendMatrices",140u,131u,ScalarKind::Float,0x0u},
    {"BlendMatrices",141u,135u,ScalarKind::Float,0x0u},
    {"BlendMatrices",142u,139u,ScalarKind::Float,0x0u},
    {"BlendMatrices",143u,143u,ScalarKind::Float,0x0u},
    {"BlendMatrices",144u,144u,ScalarKind::Float,0x0u},
    {"BlendMatrices",145u,148u,ScalarKind::Float,0x0u},
    {"BlendMatrices",146u,152u,ScalarKind::Float,0x0u},
    {"BlendMatrices",147u,156u,ScalarKind::Float,0x0u},
    {"BlendMatrices",148u,145u,ScalarKind::Float,0x0u},
    {"BlendMatrices",149u,149u,ScalarKind::Float,0x0u},
    {"BlendMatrices",150u,153u,ScalarKind::Float,0x0u},
    {"BlendMatrices",151u,157u,ScalarKind::Float,0x0u},
    {"BlendMatrices",152u,146u,ScalarKind::Float,0x0u},
    {"BlendMatrices",153u,150u,ScalarKind::Float,0x0u},
    {"BlendMatrices",154u,154u,ScalarKind::Float,0x0u},
    {"BlendMatrices",155u,158u,ScalarKind::Float,0x0u},
    {"BlendMatrices",156u,147u,ScalarKind::Float,0x0u},
    {"BlendMatrices",157u,151u,ScalarKind::Float,0x0u},
    {"BlendMatrices",158u,155u,ScalarKind::Float,0x0u},
    {"BlendMatrices",159u,159u,ScalarKind::Float,0x0u},
    {"BlendMatrices",160u,160u,ScalarKind::Float,0x0u},
    {"BlendMatrices",161u,164u,ScalarKind::Float,0x0u},
    {"BlendMatrices",162u,168u,ScalarKind::Float,0x0u},
    {"BlendMatrices",163u,172u,ScalarKind::Float,0x0u},
    {"BlendMatrices",164u,161u,ScalarKind::Float,0x0u},
    {"BlendMatrices",165u,165u,ScalarKind::Float,0x0u},
    {"BlendMatrices",166u,169u,ScalarKind::Float,0x0u},
    {"BlendMatrices",167u,173u,ScalarKind::Float,0x0u},
    {"BlendMatrices",168u,162u,ScalarKind::Float,0x0u},
    {"BlendMatrices",169u,166u,ScalarKind::Float,0x0u},
    {"BlendMatrices",170u,170u,ScalarKind::Float,0x0u},
    {"BlendMatrices",171u,174u,ScalarKind::Float,0x0u},
    {"BlendMatrices",172u,163u,ScalarKind::Float,0x0u},
    {"BlendMatrices",173u,167u,ScalarKind::Float,0x0u},
    {"BlendMatrices",174u,171u,ScalarKind::Float,0x0u},
    {"BlendMatrices",175u,175u,ScalarKind::Float,0x0u},
    {"BlendMatrices",176u,176u,ScalarKind::Float,0x0u},
    {"BlendMatrices",177u,180u,ScalarKind::Float,0x0u},
    {"BlendMatrices",178u,184u,ScalarKind::Float,0x0u},
    {"BlendMatrices",179u,188u,ScalarKind::Float,0x0u},
    {"BlendMatrices",180u,177u,ScalarKind::Float,0x0u},
    {"BlendMatrices",181u,181u,ScalarKind::Float,0x0u},
    {"BlendMatrices",182u,185u,ScalarKind::Float,0x0u},
    {"BlendMatrices",183u,189u,ScalarKind::Float,0x0u},
    {"BlendMatrices",184u,178u,ScalarKind::Float,0x0u},
    {"BlendMatrices",185u,182u,ScalarKind::Float,0x0u},
    {"BlendMatrices",186u,186u,ScalarKind::Float,0x0u},
    {"BlendMatrices",187u,190u,ScalarKind::Float,0x0u},
    {"BlendMatrices",188u,179u,ScalarKind::Float,0x0u},
    {"BlendMatrices",189u,183u,ScalarKind::Float,0x0u},
    {"BlendMatrices",190u,187u,ScalarKind::Float,0x0u},
    {"BlendMatrices",191u,191u,ScalarKind::Float,0x0u},
    {"BlendMatrices",192u,192u,ScalarKind::Float,0x0u},
    {"BlendMatrices",193u,196u,ScalarKind::Float,0x0u},
    {"BlendMatrices",194u,200u,ScalarKind::Float,0x0u},
    {"BlendMatrices",195u,204u,ScalarKind::Float,0x0u},
    {"BlendMatrices",196u,193u,ScalarKind::Float,0x0u},
    {"BlendMatrices",197u,197u,ScalarKind::Float,0x0u},
    {"BlendMatrices",198u,201u,ScalarKind::Float,0x0u},
    {"BlendMatrices",199u,205u,ScalarKind::Float,0x0u},
    {"BlendMatrices",200u,194u,ScalarKind::Float,0x0u},
    {"BlendMatrices",201u,198u,ScalarKind::Float,0x0u},
    {"BlendMatrices",202u,202u,ScalarKind::Float,0x0u},
    {"BlendMatrices",203u,206u,ScalarKind::Float,0x0u},
    {"BlendMatrices",204u,195u,ScalarKind::Float,0x0u},
    {"BlendMatrices",205u,199u,ScalarKind::Float,0x0u},
    {"BlendMatrices",206u,203u,ScalarKind::Float,0x0u},
    {"BlendMatrices",207u,207u,ScalarKind::Float,0x0u},
    {"BlendMatrices",208u,208u,ScalarKind::Float,0x0u},
    {"BlendMatrices",209u,212u,ScalarKind::Float,0x0u},
    {"BlendMatrices",210u,216u,ScalarKind::Float,0x0u},
    {"BlendMatrices",211u,220u,ScalarKind::Float,0x0u},
    {"BlendMatrices",212u,209u,ScalarKind::Float,0x0u},
    {"BlendMatrices",213u,213u,ScalarKind::Float,0x0u},
    {"BlendMatrices",214u,217u,ScalarKind::Float,0x0u},
    {"BlendMatrices",215u,221u,ScalarKind::Float,0x0u},
    {"BlendMatrices",216u,210u,ScalarKind::Float,0x0u},
    {"BlendMatrices",217u,214u,ScalarKind::Float,0x0u},
    {"BlendMatrices",218u,218u,ScalarKind::Float,0x0u},
    {"BlendMatrices",219u,222u,ScalarKind::Float,0x0u},
    {"BlendMatrices",220u,211u,ScalarKind::Float,0x0u},
    {"BlendMatrices",221u,215u,ScalarKind::Float,0x0u},
    {"BlendMatrices",222u,219u,ScalarKind::Float,0x0u},
    {"BlendMatrices",223u,223u,ScalarKind::Float,0x0u},
    {"BlendMatrices",224u,224u,ScalarKind::Float,0x0u},
    {"BlendMatrices",225u,228u,ScalarKind::Float,0x0u},
    {"BlendMatrices",226u,232u,ScalarKind::Float,0x0u},
    {"BlendMatrices",227u,236u,ScalarKind::Float,0x0u},
    {"BlendMatrices",228u,225u,ScalarKind::Float,0x0u},
    {"BlendMatrices",229u,229u,ScalarKind::Float,0x0u},
    {"BlendMatrices",230u,233u,ScalarKind::Float,0x0u},
    {"BlendMatrices",231u,237u,ScalarKind::Float,0x0u},
    {"BlendMatrices",232u,226u,ScalarKind::Float,0x0u},
    {"BlendMatrices",233u,230u,ScalarKind::Float,0x0u},
    {"BlendMatrices",234u,234u,ScalarKind::Float,0x0u},
    {"BlendMatrices",235u,238u,ScalarKind::Float,0x0u},
    {"BlendMatrices",236u,227u,ScalarKind::Float,0x0u},
    {"BlendMatrices",237u,231u,ScalarKind::Float,0x0u},
    {"BlendMatrices",238u,235u,ScalarKind::Float,0x0u},
    {"BlendMatrices",239u,239u,ScalarKind::Float,0x0u},
    {"BlendMatrices",240u,240u,ScalarKind::Float,0x0u},
    {"BlendMatrices",241u,244u,ScalarKind::Float,0x0u},
    {"BlendMatrices",242u,248u,ScalarKind::Float,0x0u},
    {"BlendMatrices",243u,252u,ScalarKind::Float,0x0u},
    {"BlendMatrices",244u,241u,ScalarKind::Float,0x0u},
    {"BlendMatrices",245u,245u,ScalarKind::Float,0x0u},
    {"BlendMatrices",246u,249u,ScalarKind::Float,0x0u},
    {"BlendMatrices",247u,253u,ScalarKind::Float,0x0u},
    {"BlendMatrices",248u,242u,ScalarKind::Float,0x0u},
    {"BlendMatrices",249u,246u,ScalarKind::Float,0x0u},
    {"BlendMatrices",250u,250u,ScalarKind::Float,0x0u},
    {"BlendMatrices",251u,254u,ScalarKind::Float,0x0u},
    {"BlendMatrices",252u,243u,ScalarKind::Float,0x0u},
    {"BlendMatrices",253u,247u,ScalarKind::Float,0x0u},
    {"BlendMatrices",254u,251u,ScalarKind::Float,0x0u},
    {"BlendMatrices",255u,255u,ScalarKind::Float,0x0u},
    {"DiffuseMin",0u,256u,ScalarKind::Float,0x0u},
    {"DiffuseMin",1u,257u,ScalarKind::Float,0x0u},
    {"DiffuseMin",2u,258u,ScalarKind::Float,0x0u},
    {"DiffuseMin",3u,259u,ScalarKind::Float,0x0u},
    {"DiffuseRange",0u,260u,ScalarKind::Float,0x0u},
    {"DiffuseRange",1u,261u,ScalarKind::Float,0x0u},
    {"DiffuseRange",2u,262u,ScalarKind::Float,0x0u},
    {"DiffuseRange",3u,263u,ScalarKind::Float,0x0u},
    {"EnvmapMin",0u,264u,ScalarKind::Float,0x0u},
    {"EnvmapMin",1u,265u,ScalarKind::Float,0x0u},
    {"EnvmapMin",2u,266u,ScalarKind::Float,0x0u},
    {"EnvmapMin",3u,267u,ScalarKind::Float,0x0u},
    {"EnvmapPower",0u,268u,ScalarKind::Float,0x0u},
    {"EnvmapRange",0u,272u,ScalarKind::Float,0x0u},
    {"EnvmapRange",1u,273u,ScalarKind::Float,0x0u},
    {"EnvmapRange",2u,274u,ScalarKind::Float,0x0u},
    {"EnvmapRange",3u,275u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",0u,276u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",1u,280u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",2u,284u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",4u,277u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",5u,281u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",6u,285u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",8u,278u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",9u,282u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",10u,286u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",12u,279u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",13u,283u,ScalarKind::Float,0x0u},
    {"LocalColourMatrix",14u,287u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",0u,288u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",1u,292u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",4u,289u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",5u,293u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",8u,290u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",9u,294u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",12u,291u,ScalarKind::Float,0x0u},
    {"LocalDirectionMatrix",13u,295u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,296u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,297u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,298u,ScalarKind::Float,0x0u},
    {"SpecularMin",0u,300u,ScalarKind::Float,0x0u},
    {"SpecularMin",1u,301u,ScalarKind::Float,0x0u},
    {"SpecularMin",2u,302u,ScalarKind::Float,0x0u},
    {"SpecularMin",3u,303u,ScalarKind::Float,0x0u},
    {"SpecularPower",0u,304u,ScalarKind::Float,0x0u},
    {"SpecularRange",0u,308u,ScalarKind::Float,0x0u},
    {"SpecularRange",1u,309u,ScalarKind::Float,0x0u},
    {"SpecularRange",2u,310u,ScalarKind::Float,0x0u},
    {"SpecularRange",3u,311u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,312u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,316u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,320u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,324u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,313u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,317u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,321u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,325u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,314u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,318u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,322u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,326u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,315u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,319u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,323u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,327u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures73[] = {
    {16u,"diffuse_sampler",true},
};
const TextureBinding shaderTextures74[] = {
    {16u,"diffuse_sampler",true},
};
const VertexInput inputs75[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,false},
    {10u,0u,2u,false},
    {5u,0u,3u,false},
    {6u,0u,4u,false},
};
const UniformBinding uniforms75[] = {
    {"AmbientColour",0u,0u,ScalarKind::Float,0x0u},
    {"AmbientColour",1u,1u,ScalarKind::Float,0x0u},
    {"AmbientColour",2u,2u,ScalarKind::Float,0x0u},
    {"AmbientColour",3u,3u,ScalarKind::Float,0x0u},
    {"FogValue",0u,4u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",0u,8u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",1u,9u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",2u,10u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",0u,12u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",1u,13u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",2u,14u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",0u,16u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",1u,17u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",2u,18u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",0u,20u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",1u,21u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",2u,22u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",3u,23u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",0u,24u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",1u,25u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",2u,26u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,28u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,29u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,30u,ScalarKind::Float,0x0u},
    {"LocalLightVec",0u,32u,ScalarKind::Float,0x0u},
    {"LocalLightVec",1u,33u,ScalarKind::Float,0x0u},
    {"LocalLightVec",2u,34u,ScalarKind::Float,0x0u},
    {"TextureOffset",0u,36u,ScalarKind::Float,0x0u},
    {"TextureOffset",1u,37u,ScalarKind::Float,0x0u},
    {"TextureOffset",2u,38u,ScalarKind::Float,0x0u},
    {"TextureOffset",3u,39u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,40u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,44u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,48u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,52u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,41u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,45u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,49u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,53u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,42u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,46u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,50u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,54u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,43u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,47u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,51u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,55u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms76[] = {
    {"DiffuseColour",0u,0u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,1u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,2u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,3u,ScalarKind::Float,0x0u},
    {"SpecularColour",0u,4u,ScalarKind::Float,0x0u},
    {"SpecularColour",1u,5u,ScalarKind::Float,0x0u},
    {"SpecularColour",2u,6u,ScalarKind::Float,0x0u},
    {"SpecularColour",3u,7u,ScalarKind::Float,0x0u},
    {"SpecularPower",0u,8u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures76[] = {
    {16u,"diffuse_sampler",true},
    {17u,"normal_sampler",true},
    {18u,"specular_sampler",true},
};
const VertexInput inputs77[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,false},
    {10u,0u,2u,false},
    {5u,0u,3u,false},
    {6u,0u,4u,false},
};
const UniformBinding uniforms77[] = {
    {"AmbientColour",0u,0u,ScalarKind::Float,0x0u},
    {"AmbientColour",1u,1u,ScalarKind::Float,0x0u},
    {"AmbientColour",2u,2u,ScalarKind::Float,0x0u},
    {"AmbientColour",3u,3u,ScalarKind::Float,0x0u},
    {"FogValue",0u,4u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",0u,8u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",1u,9u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",2u,10u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",0u,12u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",1u,13u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",2u,14u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",0u,16u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",1u,17u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",2u,18u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",0u,20u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",1u,21u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",2u,22u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",3u,23u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",0u,24u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",1u,25u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",2u,26u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,28u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,29u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,30u,ScalarKind::Float,0x0u},
    {"LocalLightVec",0u,32u,ScalarKind::Float,0x0u},
    {"LocalLightVec",1u,33u,ScalarKind::Float,0x0u},
    {"LocalLightVec",2u,34u,ScalarKind::Float,0x0u},
    {"ShadowTransform",0u,36u,ScalarKind::Float,0x0u},
    {"ShadowTransform",1u,40u,ScalarKind::Float,0x0u},
    {"ShadowTransform",2u,44u,ScalarKind::Float,0x0u},
    {"ShadowTransform",3u,48u,ScalarKind::Float,0x0u},
    {"ShadowTransform",4u,37u,ScalarKind::Float,0x0u},
    {"ShadowTransform",5u,41u,ScalarKind::Float,0x0u},
    {"ShadowTransform",6u,45u,ScalarKind::Float,0x0u},
    {"ShadowTransform",7u,49u,ScalarKind::Float,0x0u},
    {"ShadowTransform",8u,38u,ScalarKind::Float,0x0u},
    {"ShadowTransform",9u,42u,ScalarKind::Float,0x0u},
    {"ShadowTransform",10u,46u,ScalarKind::Float,0x0u},
    {"ShadowTransform",11u,50u,ScalarKind::Float,0x0u},
    {"ShadowTransform",12u,39u,ScalarKind::Float,0x0u},
    {"ShadowTransform",13u,43u,ScalarKind::Float,0x0u},
    {"ShadowTransform",14u,47u,ScalarKind::Float,0x0u},
    {"ShadowTransform",15u,51u,ScalarKind::Float,0x0u},
    {"TextureOffset",0u,52u,ScalarKind::Float,0x0u},
    {"TextureOffset",1u,53u,ScalarKind::Float,0x0u},
    {"TextureOffset",2u,54u,ScalarKind::Float,0x0u},
    {"TextureOffset",3u,55u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,56u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,60u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,64u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,68u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,57u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,61u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,65u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,69u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,58u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,62u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,66u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,70u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,59u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,63u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,67u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,71u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms78[] = {
    {"DiffuseColour",0u,0u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,1u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,2u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,3u,ScalarKind::Float,0x0u},
    {"InvShadowStrength",0u,4u,ScalarKind::Float,0x0u},
    {"SpecularColour",0u,8u,ScalarKind::Float,0x0u},
    {"SpecularColour",1u,9u,ScalarKind::Float,0x0u},
    {"SpecularColour",2u,10u,ScalarKind::Float,0x0u},
    {"SpecularColour",3u,11u,ScalarKind::Float,0x0u},
    {"SpecularPower",0u,12u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures78[] = {
    {16u,"diffuse_sampler",true},
    {17u,"normal_sampler",true},
    {19u,"XboxShadowSampler",true},
    {18u,"specular_sampler",true},
};
const UniformBinding uniforms79[] = {
    {"DiffuseColour",0u,0u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,1u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,2u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,3u,ScalarKind::Float,0x0u},
    {"InvShadowStrength",0u,4u,ScalarKind::Float,0x0u},
    {"ShadowMapScale",0u,8u,ScalarKind::Float,0x0u},
    {"SpecularColour",0u,12u,ScalarKind::Float,0x0u},
    {"SpecularColour",1u,13u,ScalarKind::Float,0x0u},
    {"SpecularColour",2u,14u,ScalarKind::Float,0x0u},
    {"SpecularColour",3u,15u,ScalarKind::Float,0x0u},
    {"SpecularPower",0u,16u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures79[] = {
    {16u,"diffuse_sampler",true},
    {17u,"normal_sampler",true},
    {19u,"XboxShadowSampler",true},
    {18u,"specular_sampler",true},
};
const UniformBinding uniforms80[] = {
    {"DiffuseColour",0u,0u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,1u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,2u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,3u,ScalarKind::Float,0x0u},
    {"InvShadowStrength",0u,4u,ScalarKind::Float,0x0u},
    {"ShadowMapScale",0u,8u,ScalarKind::Float,0x0u},
    {"SpecularColour",0u,12u,ScalarKind::Float,0x0u},
    {"SpecularColour",1u,13u,ScalarKind::Float,0x0u},
    {"SpecularColour",2u,14u,ScalarKind::Float,0x0u},
    {"SpecularColour",3u,15u,ScalarKind::Float,0x0u},
    {"SpecularPower",0u,16u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures80[] = {
    {16u,"diffuse_sampler",true},
    {17u,"normal_sampler",true},
    {19u,"XboxShadowSampler",true},
    {18u,"specular_sampler",true},
};
const UniformBinding uniforms81[] = {
    {"DiffuseColour",0u,0u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,1u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,2u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,3u,ScalarKind::Float,0x0u},
    {"InvShadowStrength",0u,4u,ScalarKind::Float,0x0u},
    {"SpecularColour",0u,8u,ScalarKind::Float,0x0u},
    {"SpecularColour",1u,9u,ScalarKind::Float,0x0u},
    {"SpecularColour",2u,10u,ScalarKind::Float,0x0u},
    {"SpecularColour",3u,11u,ScalarKind::Float,0x0u},
    {"SpecularPower",0u,12u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures81[] = {
    {16u,"diffuse_sampler",true},
    {17u,"normal_sampler",true},
    {19u,"XboxShadowSampler",true},
    {18u,"specular_sampler",true},
};
const UniformBinding uniforms82[] = {
    {"DiffuseColour",0u,0u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,1u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,2u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,3u,ScalarKind::Float,0x0u},
    {"InvShadowStrength",0u,4u,ScalarKind::Float,0x0u},
    {"SpecularColour",0u,8u,ScalarKind::Float,0x0u},
    {"SpecularColour",1u,9u,ScalarKind::Float,0x0u},
    {"SpecularColour",2u,10u,ScalarKind::Float,0x0u},
    {"SpecularColour",3u,11u,ScalarKind::Float,0x0u},
    {"SpecularPower",0u,12u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures82[] = {
    {16u,"diffuse_sampler",true},
    {17u,"normal_sampler",true},
    {19u,"XboxShadowSampler",true},
    {18u,"specular_sampler",true},
};
const VertexInput inputs83[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,false},
    {10u,0u,2u,false},
    {5u,0u,3u,false},
    {6u,0u,4u,false},
};
const UniformBinding uniforms83[] = {
    {"AmbientColour",0u,0u,ScalarKind::Float,0x0u},
    {"AmbientColour",1u,1u,ScalarKind::Float,0x0u},
    {"AmbientColour",2u,2u,ScalarKind::Float,0x0u},
    {"AmbientColour",3u,3u,ScalarKind::Float,0x0u},
    {"DiffuseColour",0u,4u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,5u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,6u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,7u,ScalarKind::Float,0x0u},
    {"FogValue",0u,8u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",0u,12u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",1u,13u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",2u,14u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",0u,16u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",1u,17u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",2u,18u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",0u,20u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",1u,21u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",2u,22u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",0u,24u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",1u,25u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",2u,26u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",3u,27u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",0u,28u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",1u,29u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",2u,30u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,32u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,33u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,34u,ScalarKind::Float,0x0u},
    {"LocalLightVec",0u,36u,ScalarKind::Float,0x0u},
    {"LocalLightVec",1u,37u,ScalarKind::Float,0x0u},
    {"LocalLightVec",2u,38u,ScalarKind::Float,0x0u},
    {"TextureOffset",0u,40u,ScalarKind::Float,0x0u},
    {"TextureOffset",1u,41u,ScalarKind::Float,0x0u},
    {"TextureOffset",2u,42u,ScalarKind::Float,0x0u},
    {"TextureOffset",3u,43u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,44u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,48u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,52u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,56u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,45u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,49u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,53u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,57u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,46u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,50u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,54u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,58u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,47u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,51u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,55u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,59u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures84[] = {
    {16u,"diffuse_sampler",true},
    {17u,"normal_sampler",true},
    {18u,"specular_sampler",true},
};
const VertexInput inputs85[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,false},
    {10u,0u,2u,false},
    {5u,0u,3u,false},
    {6u,0u,4u,false},
};
const UniformBinding uniforms85[] = {
    {"AmbientColour",0u,0u,ScalarKind::Float,0x0u},
    {"AmbientColour",1u,1u,ScalarKind::Float,0x0u},
    {"AmbientColour",2u,2u,ScalarKind::Float,0x0u},
    {"AmbientColour",3u,3u,ScalarKind::Float,0x0u},
    {"FogValue",0u,4u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",0u,8u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",1u,9u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",2u,10u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",0u,12u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",1u,13u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",2u,14u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",0u,16u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",1u,17u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",2u,18u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",0u,20u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",1u,21u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",2u,22u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",3u,23u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",0u,24u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",1u,25u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",2u,26u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,28u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,29u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,30u,ScalarKind::Float,0x0u},
    {"LocalLightVec",0u,32u,ScalarKind::Float,0x0u},
    {"LocalLightVec",1u,33u,ScalarKind::Float,0x0u},
    {"LocalLightVec",2u,34u,ScalarKind::Float,0x0u},
    {"TextureOffset",0u,36u,ScalarKind::Float,0x0u},
    {"TextureOffset",1u,37u,ScalarKind::Float,0x0u},
    {"TextureOffset",2u,38u,ScalarKind::Float,0x0u},
    {"TextureOffset",3u,39u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,40u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,44u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,48u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,52u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,41u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,45u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,49u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,53u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,42u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,46u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,50u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,54u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,43u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,47u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,51u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,55u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms86[] = {
    {"DiffuseColour",0u,0u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,1u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,2u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,3u,ScalarKind::Float,0x0u},
    {"SpecularColour",0u,4u,ScalarKind::Float,0x0u},
    {"SpecularColour",1u,5u,ScalarKind::Float,0x0u},
    {"SpecularColour",2u,6u,ScalarKind::Float,0x0u},
    {"SpecularColour",3u,7u,ScalarKind::Float,0x0u},
    {"SpecularPower",0u,8u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures86[] = {
    {16u,"diffuse_sampler",true},
    {17u,"normal_sampler",true},
    {19u,"reflected_sampler",true},
    {18u,"specular_sampler",true},
};
const VertexInput inputs87[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,false},
    {10u,0u,2u,false},
    {5u,0u,3u,false},
    {6u,0u,4u,false},
};
const UniformBinding uniforms87[] = {
    {"AmbientColour",0u,0u,ScalarKind::Float,0x0u},
    {"AmbientColour",1u,1u,ScalarKind::Float,0x0u},
    {"AmbientColour",2u,2u,ScalarKind::Float,0x0u},
    {"AmbientColour",3u,3u,ScalarKind::Float,0x0u},
    {"FogValue",0u,4u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",0u,8u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",1u,9u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",2u,10u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",0u,12u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",1u,13u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",2u,14u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",0u,16u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",1u,17u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",2u,18u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",0u,20u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",1u,21u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",2u,22u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",3u,23u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",0u,24u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",1u,25u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",2u,26u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,28u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,29u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,30u,ScalarKind::Float,0x0u},
    {"LocalLightVec",0u,32u,ScalarKind::Float,0x0u},
    {"LocalLightVec",1u,33u,ScalarKind::Float,0x0u},
    {"LocalLightVec",2u,34u,ScalarKind::Float,0x0u},
    {"ShadowTransform",0u,36u,ScalarKind::Float,0x0u},
    {"ShadowTransform",1u,40u,ScalarKind::Float,0x0u},
    {"ShadowTransform",2u,44u,ScalarKind::Float,0x0u},
    {"ShadowTransform",3u,48u,ScalarKind::Float,0x0u},
    {"ShadowTransform",4u,37u,ScalarKind::Float,0x0u},
    {"ShadowTransform",5u,41u,ScalarKind::Float,0x0u},
    {"ShadowTransform",6u,45u,ScalarKind::Float,0x0u},
    {"ShadowTransform",7u,49u,ScalarKind::Float,0x0u},
    {"ShadowTransform",8u,38u,ScalarKind::Float,0x0u},
    {"ShadowTransform",9u,42u,ScalarKind::Float,0x0u},
    {"ShadowTransform",10u,46u,ScalarKind::Float,0x0u},
    {"ShadowTransform",11u,50u,ScalarKind::Float,0x0u},
    {"ShadowTransform",12u,39u,ScalarKind::Float,0x0u},
    {"ShadowTransform",13u,43u,ScalarKind::Float,0x0u},
    {"ShadowTransform",14u,47u,ScalarKind::Float,0x0u},
    {"ShadowTransform",15u,51u,ScalarKind::Float,0x0u},
    {"TextureOffset",0u,52u,ScalarKind::Float,0x0u},
    {"TextureOffset",1u,53u,ScalarKind::Float,0x0u},
    {"TextureOffset",2u,54u,ScalarKind::Float,0x0u},
    {"TextureOffset",3u,55u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,56u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,60u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,64u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,68u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,57u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,61u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,65u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,69u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,58u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,62u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,66u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,70u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,59u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,63u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,67u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,71u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms88[] = {
    {"DiffuseColour",0u,0u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,1u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,2u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,3u,ScalarKind::Float,0x0u},
    {"InvShadowStrength",0u,4u,ScalarKind::Float,0x0u},
    {"SpecularColour",0u,8u,ScalarKind::Float,0x0u},
    {"SpecularColour",1u,9u,ScalarKind::Float,0x0u},
    {"SpecularColour",2u,10u,ScalarKind::Float,0x0u},
    {"SpecularColour",3u,11u,ScalarKind::Float,0x0u},
    {"SpecularPower",0u,12u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures88[] = {
    {16u,"diffuse_sampler",true},
    {17u,"normal_sampler",true},
    {19u,"reflected_sampler",true},
    {20u,"shadow_sampler",true},
    {18u,"specular_sampler",true},
};
const UniformBinding uniforms89[] = {
    {"DiffuseColour",0u,0u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,1u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,2u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,3u,ScalarKind::Float,0x0u},
    {"InvShadowStrength",0u,4u,ScalarKind::Float,0x0u},
    {"ShadowMapScale",0u,8u,ScalarKind::Float,0x0u},
    {"SpecularColour",0u,12u,ScalarKind::Float,0x0u},
    {"SpecularColour",1u,13u,ScalarKind::Float,0x0u},
    {"SpecularColour",2u,14u,ScalarKind::Float,0x0u},
    {"SpecularColour",3u,15u,ScalarKind::Float,0x0u},
    {"SpecularPower",0u,16u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures89[] = {
    {16u,"diffuse_sampler",true},
    {17u,"normal_sampler",true},
    {19u,"reflected_sampler",true},
    {20u,"shadow_sampler",true},
    {18u,"specular_sampler",true},
};
const UniformBinding uniforms90[] = {
    {"DiffuseColour",0u,0u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,1u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,2u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,3u,ScalarKind::Float,0x0u},
    {"InvShadowStrength",0u,4u,ScalarKind::Float,0x0u},
    {"ShadowMapScale",0u,8u,ScalarKind::Float,0x0u},
    {"SpecularColour",0u,12u,ScalarKind::Float,0x0u},
    {"SpecularColour",1u,13u,ScalarKind::Float,0x0u},
    {"SpecularColour",2u,14u,ScalarKind::Float,0x0u},
    {"SpecularColour",3u,15u,ScalarKind::Float,0x0u},
    {"SpecularPower",0u,16u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures90[] = {
    {16u,"diffuse_sampler",true},
    {17u,"normal_sampler",true},
    {19u,"reflected_sampler",true},
    {20u,"shadow_sampler",true},
    {18u,"specular_sampler",true},
};
const UniformBinding uniforms91[] = {
    {"DiffuseColour",0u,0u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,1u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,2u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,3u,ScalarKind::Float,0x0u},
    {"InvShadowStrength",0u,4u,ScalarKind::Float,0x0u},
    {"SpecularColour",0u,8u,ScalarKind::Float,0x0u},
    {"SpecularColour",1u,9u,ScalarKind::Float,0x0u},
    {"SpecularColour",2u,10u,ScalarKind::Float,0x0u},
    {"SpecularColour",3u,11u,ScalarKind::Float,0x0u},
    {"SpecularPower",0u,12u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures91[] = {
    {16u,"diffuse_sampler",true},
    {17u,"normal_sampler",true},
    {19u,"reflected_sampler",true},
    {20u,"shadow_sampler",true},
    {18u,"specular_sampler",true},
};
const UniformBinding uniforms92[] = {
    {"DiffuseColour",0u,0u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,1u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,2u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,3u,ScalarKind::Float,0x0u},
    {"InvShadowStrength",0u,4u,ScalarKind::Float,0x0u},
    {"SpecularColour",0u,8u,ScalarKind::Float,0x0u},
    {"SpecularColour",1u,9u,ScalarKind::Float,0x0u},
    {"SpecularColour",2u,10u,ScalarKind::Float,0x0u},
    {"SpecularColour",3u,11u,ScalarKind::Float,0x0u},
    {"SpecularPower",0u,12u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures92[] = {
    {16u,"diffuse_sampler",true},
    {17u,"normal_sampler",true},
    {19u,"reflected_sampler",true},
    {20u,"shadow_sampler",true},
    {18u,"specular_sampler",true},
};
const VertexInput inputs93[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,false},
    {10u,0u,2u,false},
    {5u,0u,3u,false},
    {6u,0u,4u,false},
};
const UniformBinding uniforms93[] = {
    {"AmbientColour",0u,0u,ScalarKind::Float,0x0u},
    {"AmbientColour",1u,1u,ScalarKind::Float,0x0u},
    {"AmbientColour",2u,2u,ScalarKind::Float,0x0u},
    {"AmbientColour",3u,3u,ScalarKind::Float,0x0u},
    {"DiffuseColour",0u,4u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,5u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,6u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,7u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,8u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,9u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,10u,ScalarKind::Float,0x0u},
    {"LocalLightVec",0u,12u,ScalarKind::Float,0x0u},
    {"LocalLightVec",1u,13u,ScalarKind::Float,0x0u},
    {"LocalLightVec",2u,14u,ScalarKind::Float,0x0u},
    {"TextureOffset",0u,16u,ScalarKind::Float,0x0u},
    {"TextureOffset",1u,17u,ScalarKind::Float,0x0u},
    {"TextureOffset",2u,18u,ScalarKind::Float,0x0u},
    {"TextureOffset",3u,19u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,20u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,24u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,28u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,32u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,21u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,25u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,29u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,33u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,22u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,26u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,30u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,34u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,23u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,27u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,31u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,35u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms94[] = {
    {"SpecularColour",0u,0u,ScalarKind::Float,0x0u},
    {"SpecularColour",1u,1u,ScalarKind::Float,0x0u},
    {"SpecularColour",2u,2u,ScalarKind::Float,0x0u},
    {"SpecularColour",3u,3u,ScalarKind::Float,0x0u},
};
const TextureBinding shaderTextures94[] = {
    {16u,"diffuse_sampler",true},
    {18u,"normal_sampler",true},
    {17u,"reflected_sampler",true},
    {19u,"specular_sampler",true},
};
const VertexInput inputs95[] = {
    {0u,0u,0u,false},
    {3u,0u,1u,true},
    {10u,0u,2u,true},
    {10u,1u,11u,true},
    {5u,0u,3u,true},
    {5u,1u,4u,true},
    {5u,2u,5u,true},
    {5u,3u,6u,true},
    {5u,4u,7u,true},
    {5u,5u,8u,true},
    {5u,6u,9u,true},
    {5u,7u,10u,true},
};
const UniformBinding uniforms95[] = {
    {"$world",0u,0u,ScalarKind::Float,0x0u},
    {"$world",1u,1u,ScalarKind::Float,0x0u},
    {"$world",2u,2u,ScalarKind::Float,0x0u},
    {"$world",3u,3u,ScalarKind::Float,0x0u},
    {"$world",4u,4u,ScalarKind::Float,0x0u},
    {"$world",5u,5u,ScalarKind::Float,0x0u},
    {"$world",6u,6u,ScalarKind::Float,0x0u},
    {"$world",7u,7u,ScalarKind::Float,0x0u},
    {"$world",8u,8u,ScalarKind::Float,0x0u},
    {"$world",9u,9u,ScalarKind::Float,0x0u},
    {"$world",10u,10u,ScalarKind::Float,0x0u},
    {"$world",11u,11u,ScalarKind::Float,0x0u},
    {"$world",12u,12u,ScalarKind::Float,0x0u},
    {"$world",13u,13u,ScalarKind::Float,0x0u},
    {"$world",14u,14u,ScalarKind::Float,0x0u},
    {"$world",15u,15u,ScalarKind::Float,0x0u},
    {"$view",0u,16u,ScalarKind::Float,0x0u},
    {"$view",1u,17u,ScalarKind::Float,0x0u},
    {"$view",2u,18u,ScalarKind::Float,0x0u},
    {"$view",3u,19u,ScalarKind::Float,0x0u},
    {"$view",4u,20u,ScalarKind::Float,0x0u},
    {"$view",5u,21u,ScalarKind::Float,0x0u},
    {"$view",6u,22u,ScalarKind::Float,0x0u},
    {"$view",7u,23u,ScalarKind::Float,0x0u},
    {"$view",8u,24u,ScalarKind::Float,0x0u},
    {"$view",9u,25u,ScalarKind::Float,0x0u},
    {"$view",10u,26u,ScalarKind::Float,0x0u},
    {"$view",11u,27u,ScalarKind::Float,0x0u},
    {"$view",12u,28u,ScalarKind::Float,0x0u},
    {"$view",13u,29u,ScalarKind::Float,0x0u},
    {"$view",14u,30u,ScalarKind::Float,0x0u},
    {"$view",15u,31u,ScalarKind::Float,0x0u},
    {"$projection",0u,32u,ScalarKind::Float,0x0u},
    {"$projection",1u,33u,ScalarKind::Float,0x0u},
    {"$projection",2u,34u,ScalarKind::Float,0x0u},
    {"$projection",3u,35u,ScalarKind::Float,0x0u},
    {"$projection",4u,36u,ScalarKind::Float,0x0u},
    {"$projection",5u,37u,ScalarKind::Float,0x0u},
    {"$projection",6u,38u,ScalarKind::Float,0x0u},
    {"$projection",7u,39u,ScalarKind::Float,0x0u},
    {"$projection",8u,40u,ScalarKind::Float,0x0u},
    {"$projection",9u,41u,ScalarKind::Float,0x0u},
    {"$projection",10u,42u,ScalarKind::Float,0x0u},
    {"$projection",11u,43u,ScalarKind::Float,0x0u},
    {"$projection",12u,44u,ScalarKind::Float,0x0u},
    {"$projection",13u,45u,ScalarKind::Float,0x0u},
    {"$projection",14u,46u,ScalarKind::Float,0x0u},
    {"$projection",15u,47u,ScalarKind::Float,0x0u},
    {"$viewport",0u,48u,ScalarKind::Float,0x0u},
    {"$viewport",1u,49u,ScalarKind::Float,0x0u},
    {"$viewport",2u,50u,ScalarKind::Float,0x0u},
    {"$viewport",3u,51u,ScalarKind::Float,0x0u},
    {"$materialDiffuse",0u,52u,ScalarKind::Float,0x0u},
    {"$materialDiffuse",1u,53u,ScalarKind::Float,0x0u},
    {"$materialDiffuse",2u,54u,ScalarKind::Float,0x0u},
    {"$materialDiffuse",3u,55u,ScalarKind::Float,0x0u},
    {"$materialAmbient",0u,56u,ScalarKind::Float,0x0u},
    {"$materialAmbient",1u,57u,ScalarKind::Float,0x0u},
    {"$materialAmbient",2u,58u,ScalarKind::Float,0x0u},
    {"$materialAmbient",3u,59u,ScalarKind::Float,0x0u},
    {"$materialEmissive",0u,60u,ScalarKind::Float,0x0u},
    {"$materialEmissive",1u,61u,ScalarKind::Float,0x0u},
    {"$materialEmissive",2u,62u,ScalarKind::Float,0x0u},
    {"$materialEmissive",3u,63u,ScalarKind::Float,0x0u},
    {"$ambientColour",0u,64u,ScalarKind::Float,0x0u},
    {"$ambientColour",1u,65u,ScalarKind::Float,0x0u},
    {"$ambientColour",2u,66u,ScalarKind::Float,0x0u},
    {"$ambientColour",3u,67u,ScalarKind::Float,0x0u},
    {"$transformed",0u,68u,ScalarKind::Float,0x0u},
    {"$transformed",1u,69u,ScalarKind::Float,0x0u},
    {"$transformed",2u,70u,ScalarKind::Float,0x0u},
    {"$transformed",3u,71u,ScalarKind::Float,0x0u},
    {"$lighting",0u,72u,ScalarKind::Float,0x0u},
    {"$lighting",1u,73u,ScalarKind::Float,0x0u},
    {"$lighting",2u,74u,ScalarKind::Float,0x0u},
    {"$lighting",3u,75u,ScalarKind::Float,0x0u},
    {"$vertexColour",0u,76u,ScalarKind::Float,0x0u},
    {"$vertexColour",1u,77u,ScalarKind::Float,0x0u},
    {"$vertexColour",2u,78u,ScalarKind::Float,0x0u},
    {"$vertexColour",3u,79u,ScalarKind::Float,0x0u},
    {"$pointSize",0u,80u,ScalarKind::Float,0x0u},
    {"$pointSize",1u,81u,ScalarKind::Float,0x0u},
    {"$pointSize",2u,82u,ScalarKind::Float,0x0u},
    {"$pointSize",3u,83u,ScalarKind::Float,0x0u},
    {"$light0Position",0u,84u,ScalarKind::Float,0x0u},
    {"$light0Position",1u,85u,ScalarKind::Float,0x0u},
    {"$light0Position",2u,86u,ScalarKind::Float,0x0u},
    {"$light0Position",3u,87u,ScalarKind::Float,0x0u},
    {"$light1Position",0u,88u,ScalarKind::Float,0x0u},
    {"$light1Position",1u,89u,ScalarKind::Float,0x0u},
    {"$light1Position",2u,90u,ScalarKind::Float,0x0u},
    {"$light1Position",3u,91u,ScalarKind::Float,0x0u},
    {"$light2Position",0u,92u,ScalarKind::Float,0x0u},
    {"$light2Position",1u,93u,ScalarKind::Float,0x0u},
    {"$light2Position",2u,94u,ScalarKind::Float,0x0u},
    {"$light2Position",3u,95u,ScalarKind::Float,0x0u},
    {"$light3Position",0u,96u,ScalarKind::Float,0x0u},
    {"$light3Position",1u,97u,ScalarKind::Float,0x0u},
    {"$light3Position",2u,98u,ScalarKind::Float,0x0u},
    {"$light3Position",3u,99u,ScalarKind::Float,0x0u},
    {"$light4Position",0u,100u,ScalarKind::Float,0x0u},
    {"$light4Position",1u,101u,ScalarKind::Float,0x0u},
    {"$light4Position",2u,102u,ScalarKind::Float,0x0u},
    {"$light4Position",3u,103u,ScalarKind::Float,0x0u},
    {"$light5Position",0u,104u,ScalarKind::Float,0x0u},
    {"$light5Position",1u,105u,ScalarKind::Float,0x0u},
    {"$light5Position",2u,106u,ScalarKind::Float,0x0u},
    {"$light5Position",3u,107u,ScalarKind::Float,0x0u},
    {"$light6Position",0u,108u,ScalarKind::Float,0x0u},
    {"$light6Position",1u,109u,ScalarKind::Float,0x0u},
    {"$light6Position",2u,110u,ScalarKind::Float,0x0u},
    {"$light6Position",3u,111u,ScalarKind::Float,0x0u},
    {"$light7Position",0u,112u,ScalarKind::Float,0x0u},
    {"$light7Position",1u,113u,ScalarKind::Float,0x0u},
    {"$light7Position",2u,114u,ScalarKind::Float,0x0u},
    {"$light7Position",3u,115u,ScalarKind::Float,0x0u},
    {"$light0Direction",0u,116u,ScalarKind::Float,0x0u},
    {"$light0Direction",1u,117u,ScalarKind::Float,0x0u},
    {"$light0Direction",2u,118u,ScalarKind::Float,0x0u},
    {"$light0Direction",3u,119u,ScalarKind::Float,0x0u},
    {"$light1Direction",0u,120u,ScalarKind::Float,0x0u},
    {"$light1Direction",1u,121u,ScalarKind::Float,0x0u},
    {"$light1Direction",2u,122u,ScalarKind::Float,0x0u},
    {"$light1Direction",3u,123u,ScalarKind::Float,0x0u},
    {"$light2Direction",0u,124u,ScalarKind::Float,0x0u},
    {"$light2Direction",1u,125u,ScalarKind::Float,0x0u},
    {"$light2Direction",2u,126u,ScalarKind::Float,0x0u},
    {"$light2Direction",3u,127u,ScalarKind::Float,0x0u},
    {"$light3Direction",0u,128u,ScalarKind::Float,0x0u},
    {"$light3Direction",1u,129u,ScalarKind::Float,0x0u},
    {"$light3Direction",2u,130u,ScalarKind::Float,0x0u},
    {"$light3Direction",3u,131u,ScalarKind::Float,0x0u},
    {"$light4Direction",0u,132u,ScalarKind::Float,0x0u},
    {"$light4Direction",1u,133u,ScalarKind::Float,0x0u},
    {"$light4Direction",2u,134u,ScalarKind::Float,0x0u},
    {"$light4Direction",3u,135u,ScalarKind::Float,0x0u},
    {"$light5Direction",0u,136u,ScalarKind::Float,0x0u},
    {"$light5Direction",1u,137u,ScalarKind::Float,0x0u},
    {"$light5Direction",2u,138u,ScalarKind::Float,0x0u},
    {"$light5Direction",3u,139u,ScalarKind::Float,0x0u},
    {"$light6Direction",0u,140u,ScalarKind::Float,0x0u},
    {"$light6Direction",1u,141u,ScalarKind::Float,0x0u},
    {"$light6Direction",2u,142u,ScalarKind::Float,0x0u},
    {"$light6Direction",3u,143u,ScalarKind::Float,0x0u},
    {"$light7Direction",0u,144u,ScalarKind::Float,0x0u},
    {"$light7Direction",1u,145u,ScalarKind::Float,0x0u},
    {"$light7Direction",2u,146u,ScalarKind::Float,0x0u},
    {"$light7Direction",3u,147u,ScalarKind::Float,0x0u},
    {"$light0Diffuse",0u,148u,ScalarKind::Float,0x0u},
    {"$light0Diffuse",1u,149u,ScalarKind::Float,0x0u},
    {"$light0Diffuse",2u,150u,ScalarKind::Float,0x0u},
    {"$light0Diffuse",3u,151u,ScalarKind::Float,0x0u},
    {"$light1Diffuse",0u,152u,ScalarKind::Float,0x0u},
    {"$light1Diffuse",1u,153u,ScalarKind::Float,0x0u},
    {"$light1Diffuse",2u,154u,ScalarKind::Float,0x0u},
    {"$light1Diffuse",3u,155u,ScalarKind::Float,0x0u},
    {"$light2Diffuse",0u,156u,ScalarKind::Float,0x0u},
    {"$light2Diffuse",1u,157u,ScalarKind::Float,0x0u},
    {"$light2Diffuse",2u,158u,ScalarKind::Float,0x0u},
    {"$light2Diffuse",3u,159u,ScalarKind::Float,0x0u},
    {"$light3Diffuse",0u,160u,ScalarKind::Float,0x0u},
    {"$light3Diffuse",1u,161u,ScalarKind::Float,0x0u},
    {"$light3Diffuse",2u,162u,ScalarKind::Float,0x0u},
    {"$light3Diffuse",3u,163u,ScalarKind::Float,0x0u},
    {"$light4Diffuse",0u,164u,ScalarKind::Float,0x0u},
    {"$light4Diffuse",1u,165u,ScalarKind::Float,0x0u},
    {"$light4Diffuse",2u,166u,ScalarKind::Float,0x0u},
    {"$light4Diffuse",3u,167u,ScalarKind::Float,0x0u},
    {"$light5Diffuse",0u,168u,ScalarKind::Float,0x0u},
    {"$light5Diffuse",1u,169u,ScalarKind::Float,0x0u},
    {"$light5Diffuse",2u,170u,ScalarKind::Float,0x0u},
    {"$light5Diffuse",3u,171u,ScalarKind::Float,0x0u},
    {"$light6Diffuse",0u,172u,ScalarKind::Float,0x0u},
    {"$light6Diffuse",1u,173u,ScalarKind::Float,0x0u},
    {"$light6Diffuse",2u,174u,ScalarKind::Float,0x0u},
    {"$light6Diffuse",3u,175u,ScalarKind::Float,0x0u},
    {"$light7Diffuse",0u,176u,ScalarKind::Float,0x0u},
    {"$light7Diffuse",1u,177u,ScalarKind::Float,0x0u},
    {"$light7Diffuse",2u,178u,ScalarKind::Float,0x0u},
    {"$light7Diffuse",3u,179u,ScalarKind::Float,0x0u},
    {"$light0Ambient",0u,180u,ScalarKind::Float,0x0u},
    {"$light0Ambient",1u,181u,ScalarKind::Float,0x0u},
    {"$light0Ambient",2u,182u,ScalarKind::Float,0x0u},
    {"$light0Ambient",3u,183u,ScalarKind::Float,0x0u},
    {"$light1Ambient",0u,184u,ScalarKind::Float,0x0u},
    {"$light1Ambient",1u,185u,ScalarKind::Float,0x0u},
    {"$light1Ambient",2u,186u,ScalarKind::Float,0x0u},
    {"$light1Ambient",3u,187u,ScalarKind::Float,0x0u},
    {"$light2Ambient",0u,188u,ScalarKind::Float,0x0u},
    {"$light2Ambient",1u,189u,ScalarKind::Float,0x0u},
    {"$light2Ambient",2u,190u,ScalarKind::Float,0x0u},
    {"$light2Ambient",3u,191u,ScalarKind::Float,0x0u},
    {"$light3Ambient",0u,192u,ScalarKind::Float,0x0u},
    {"$light3Ambient",1u,193u,ScalarKind::Float,0x0u},
    {"$light3Ambient",2u,194u,ScalarKind::Float,0x0u},
    {"$light3Ambient",3u,195u,ScalarKind::Float,0x0u},
    {"$light4Ambient",0u,196u,ScalarKind::Float,0x0u},
    {"$light4Ambient",1u,197u,ScalarKind::Float,0x0u},
    {"$light4Ambient",2u,198u,ScalarKind::Float,0x0u},
    {"$light4Ambient",3u,199u,ScalarKind::Float,0x0u},
    {"$light5Ambient",0u,200u,ScalarKind::Float,0x0u},
    {"$light5Ambient",1u,201u,ScalarKind::Float,0x0u},
    {"$light5Ambient",2u,202u,ScalarKind::Float,0x0u},
    {"$light5Ambient",3u,203u,ScalarKind::Float,0x0u},
    {"$light6Ambient",0u,204u,ScalarKind::Float,0x0u},
    {"$light6Ambient",1u,205u,ScalarKind::Float,0x0u},
    {"$light6Ambient",2u,206u,ScalarKind::Float,0x0u},
    {"$light6Ambient",3u,207u,ScalarKind::Float,0x0u},
    {"$light7Ambient",0u,208u,ScalarKind::Float,0x0u},
    {"$light7Ambient",1u,209u,ScalarKind::Float,0x0u},
    {"$light7Ambient",2u,210u,ScalarKind::Float,0x0u},
    {"$light7Ambient",3u,211u,ScalarKind::Float,0x0u},
    {"$light0Attenuation",0u,212u,ScalarKind::Float,0x0u},
    {"$light0Attenuation",1u,213u,ScalarKind::Float,0x0u},
    {"$light0Attenuation",2u,214u,ScalarKind::Float,0x0u},
    {"$light0Attenuation",3u,215u,ScalarKind::Float,0x0u},
    {"$light1Attenuation",0u,216u,ScalarKind::Float,0x0u},
    {"$light1Attenuation",1u,217u,ScalarKind::Float,0x0u},
    {"$light1Attenuation",2u,218u,ScalarKind::Float,0x0u},
    {"$light1Attenuation",3u,219u,ScalarKind::Float,0x0u},
    {"$light2Attenuation",0u,220u,ScalarKind::Float,0x0u},
    {"$light2Attenuation",1u,221u,ScalarKind::Float,0x0u},
    {"$light2Attenuation",2u,222u,ScalarKind::Float,0x0u},
    {"$light2Attenuation",3u,223u,ScalarKind::Float,0x0u},
    {"$light3Attenuation",0u,224u,ScalarKind::Float,0x0u},
    {"$light3Attenuation",1u,225u,ScalarKind::Float,0x0u},
    {"$light3Attenuation",2u,226u,ScalarKind::Float,0x0u},
    {"$light3Attenuation",3u,227u,ScalarKind::Float,0x0u},
    {"$light4Attenuation",0u,228u,ScalarKind::Float,0x0u},
    {"$light4Attenuation",1u,229u,ScalarKind::Float,0x0u},
    {"$light4Attenuation",2u,230u,ScalarKind::Float,0x0u},
    {"$light4Attenuation",3u,231u,ScalarKind::Float,0x0u},
    {"$light5Attenuation",0u,232u,ScalarKind::Float,0x0u},
    {"$light5Attenuation",1u,233u,ScalarKind::Float,0x0u},
    {"$light5Attenuation",2u,234u,ScalarKind::Float,0x0u},
    {"$light5Attenuation",3u,235u,ScalarKind::Float,0x0u},
    {"$light6Attenuation",0u,236u,ScalarKind::Float,0x0u},
    {"$light6Attenuation",1u,237u,ScalarKind::Float,0x0u},
    {"$light6Attenuation",2u,238u,ScalarKind::Float,0x0u},
    {"$light6Attenuation",3u,239u,ScalarKind::Float,0x0u},
    {"$light7Attenuation",0u,240u,ScalarKind::Float,0x0u},
    {"$light7Attenuation",1u,241u,ScalarKind::Float,0x0u},
    {"$light7Attenuation",2u,242u,ScalarKind::Float,0x0u},
    {"$light7Attenuation",3u,243u,ScalarKind::Float,0x0u},
    {"$light0Cone",0u,244u,ScalarKind::Float,0x0u},
    {"$light0Cone",1u,245u,ScalarKind::Float,0x0u},
    {"$light0Cone",2u,246u,ScalarKind::Float,0x0u},
    {"$light0Cone",3u,247u,ScalarKind::Float,0x0u},
    {"$light1Cone",0u,248u,ScalarKind::Float,0x0u},
    {"$light1Cone",1u,249u,ScalarKind::Float,0x0u},
    {"$light1Cone",2u,250u,ScalarKind::Float,0x0u},
    {"$light1Cone",3u,251u,ScalarKind::Float,0x0u},
    {"$light2Cone",0u,252u,ScalarKind::Float,0x0u},
    {"$light2Cone",1u,253u,ScalarKind::Float,0x0u},
    {"$light2Cone",2u,254u,ScalarKind::Float,0x0u},
    {"$light2Cone",3u,255u,ScalarKind::Float,0x0u},
    {"$light3Cone",0u,256u,ScalarKind::Float,0x0u},
    {"$light3Cone",1u,257u,ScalarKind::Float,0x0u},
    {"$light3Cone",2u,258u,ScalarKind::Float,0x0u},
    {"$light3Cone",3u,259u,ScalarKind::Float,0x0u},
    {"$light4Cone",0u,260u,ScalarKind::Float,0x0u},
    {"$light4Cone",1u,261u,ScalarKind::Float,0x0u},
    {"$light4Cone",2u,262u,ScalarKind::Float,0x0u},
    {"$light4Cone",3u,263u,ScalarKind::Float,0x0u},
    {"$light5Cone",0u,264u,ScalarKind::Float,0x0u},
    {"$light5Cone",1u,265u,ScalarKind::Float,0x0u},
    {"$light5Cone",2u,266u,ScalarKind::Float,0x0u},
    {"$light5Cone",3u,267u,ScalarKind::Float,0x0u},
    {"$light6Cone",0u,268u,ScalarKind::Float,0x0u},
    {"$light6Cone",1u,269u,ScalarKind::Float,0x0u},
    {"$light6Cone",2u,270u,ScalarKind::Float,0x0u},
    {"$light6Cone",3u,271u,ScalarKind::Float,0x0u},
    {"$light7Cone",0u,272u,ScalarKind::Float,0x0u},
    {"$light7Cone",1u,273u,ScalarKind::Float,0x0u},
    {"$light7Cone",2u,274u,ScalarKind::Float,0x0u},
    {"$light7Cone",3u,275u,ScalarKind::Float,0x0u},
    {"$light0Type",0u,276u,ScalarKind::Float,0x0u},
    {"$light0Type",1u,277u,ScalarKind::Float,0x0u},
    {"$light0Type",2u,278u,ScalarKind::Float,0x0u},
    {"$light0Type",3u,279u,ScalarKind::Float,0x0u},
    {"$light1Type",0u,280u,ScalarKind::Float,0x0u},
    {"$light1Type",1u,281u,ScalarKind::Float,0x0u},
    {"$light1Type",2u,282u,ScalarKind::Float,0x0u},
    {"$light1Type",3u,283u,ScalarKind::Float,0x0u},
    {"$light2Type",0u,284u,ScalarKind::Float,0x0u},
    {"$light2Type",1u,285u,ScalarKind::Float,0x0u},
    {"$light2Type",2u,286u,ScalarKind::Float,0x0u},
    {"$light2Type",3u,287u,ScalarKind::Float,0x0u},
    {"$light3Type",0u,288u,ScalarKind::Float,0x0u},
    {"$light3Type",1u,289u,ScalarKind::Float,0x0u},
    {"$light3Type",2u,290u,ScalarKind::Float,0x0u},
    {"$light3Type",3u,291u,ScalarKind::Float,0x0u},
    {"$light4Type",0u,292u,ScalarKind::Float,0x0u},
    {"$light4Type",1u,293u,ScalarKind::Float,0x0u},
    {"$light4Type",2u,294u,ScalarKind::Float,0x0u},
    {"$light4Type",3u,295u,ScalarKind::Float,0x0u},
    {"$light5Type",0u,296u,ScalarKind::Float,0x0u},
    {"$light5Type",1u,297u,ScalarKind::Float,0x0u},
    {"$light5Type",2u,298u,ScalarKind::Float,0x0u},
    {"$light5Type",3u,299u,ScalarKind::Float,0x0u},
    {"$light6Type",0u,300u,ScalarKind::Float,0x0u},
    {"$light6Type",1u,301u,ScalarKind::Float,0x0u},
    {"$light6Type",2u,302u,ScalarKind::Float,0x0u},
    {"$light6Type",3u,303u,ScalarKind::Float,0x0u},
    {"$light7Type",0u,304u,ScalarKind::Float,0x0u},
    {"$light7Type",1u,305u,ScalarKind::Float,0x0u},
    {"$light7Type",2u,306u,ScalarKind::Float,0x0u},
    {"$light7Type",3u,307u,ScalarKind::Float,0x0u},
    {"$light0Enabled",0u,308u,ScalarKind::Float,0x0u},
    {"$light0Enabled",1u,309u,ScalarKind::Float,0x0u},
    {"$light0Enabled",2u,310u,ScalarKind::Float,0x0u},
    {"$light0Enabled",3u,311u,ScalarKind::Float,0x0u},
    {"$light1Enabled",0u,312u,ScalarKind::Float,0x0u},
    {"$light1Enabled",1u,313u,ScalarKind::Float,0x0u},
    {"$light1Enabled",2u,314u,ScalarKind::Float,0x0u},
    {"$light1Enabled",3u,315u,ScalarKind::Float,0x0u},
    {"$light2Enabled",0u,316u,ScalarKind::Float,0x0u},
    {"$light2Enabled",1u,317u,ScalarKind::Float,0x0u},
    {"$light2Enabled",2u,318u,ScalarKind::Float,0x0u},
    {"$light2Enabled",3u,319u,ScalarKind::Float,0x0u},
    {"$light3Enabled",0u,320u,ScalarKind::Float,0x0u},
    {"$light3Enabled",1u,321u,ScalarKind::Float,0x0u},
    {"$light3Enabled",2u,322u,ScalarKind::Float,0x0u},
    {"$light3Enabled",3u,323u,ScalarKind::Float,0x0u},
    {"$light4Enabled",0u,324u,ScalarKind::Float,0x0u},
    {"$light4Enabled",1u,325u,ScalarKind::Float,0x0u},
    {"$light4Enabled",2u,326u,ScalarKind::Float,0x0u},
    {"$light4Enabled",3u,327u,ScalarKind::Float,0x0u},
    {"$light5Enabled",0u,328u,ScalarKind::Float,0x0u},
    {"$light5Enabled",1u,329u,ScalarKind::Float,0x0u},
    {"$light5Enabled",2u,330u,ScalarKind::Float,0x0u},
    {"$light5Enabled",3u,331u,ScalarKind::Float,0x0u},
    {"$light6Enabled",0u,332u,ScalarKind::Float,0x0u},
    {"$light6Enabled",1u,333u,ScalarKind::Float,0x0u},
    {"$light6Enabled",2u,334u,ScalarKind::Float,0x0u},
    {"$light6Enabled",3u,335u,ScalarKind::Float,0x0u},
    {"$light7Enabled",0u,336u,ScalarKind::Float,0x0u},
    {"$light7Enabled",1u,337u,ScalarKind::Float,0x0u},
    {"$light7Enabled",2u,338u,ScalarKind::Float,0x0u},
    {"$light7Enabled",3u,339u,ScalarKind::Float,0x0u},
    {"$textureTransform0",0u,340u,ScalarKind::Float,0x0u},
    {"$textureTransform0",1u,341u,ScalarKind::Float,0x0u},
    {"$textureTransform0",2u,342u,ScalarKind::Float,0x0u},
    {"$textureTransform0",3u,343u,ScalarKind::Float,0x0u},
    {"$textureTransform0",4u,344u,ScalarKind::Float,0x0u},
    {"$textureTransform0",5u,345u,ScalarKind::Float,0x0u},
    {"$textureTransform0",6u,346u,ScalarKind::Float,0x0u},
    {"$textureTransform0",7u,347u,ScalarKind::Float,0x0u},
    {"$textureTransform0",8u,348u,ScalarKind::Float,0x0u},
    {"$textureTransform0",9u,349u,ScalarKind::Float,0x0u},
    {"$textureTransform0",10u,350u,ScalarKind::Float,0x0u},
    {"$textureTransform0",11u,351u,ScalarKind::Float,0x0u},
    {"$textureTransform0",12u,352u,ScalarKind::Float,0x0u},
    {"$textureTransform0",13u,353u,ScalarKind::Float,0x0u},
    {"$textureTransform0",14u,354u,ScalarKind::Float,0x0u},
    {"$textureTransform0",15u,355u,ScalarKind::Float,0x0u},
    {"$textureCoordinate0",0u,356u,ScalarKind::Float,0x0u},
    {"$textureCoordinate0",1u,357u,ScalarKind::Float,0x0u},
    {"$textureCoordinate0",2u,358u,ScalarKind::Float,0x0u},
    {"$textureCoordinate0",3u,359u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,360u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,361u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,362u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,363u,ScalarKind::Float,0x0u},
    {"$textureTransform1",0u,364u,ScalarKind::Float,0x0u},
    {"$textureTransform1",1u,365u,ScalarKind::Float,0x0u},
    {"$textureTransform1",2u,366u,ScalarKind::Float,0x0u},
    {"$textureTransform1",3u,367u,ScalarKind::Float,0x0u},
    {"$textureTransform1",4u,368u,ScalarKind::Float,0x0u},
    {"$textureTransform1",5u,369u,ScalarKind::Float,0x0u},
    {"$textureTransform1",6u,370u,ScalarKind::Float,0x0u},
    {"$textureTransform1",7u,371u,ScalarKind::Float,0x0u},
    {"$textureTransform1",8u,372u,ScalarKind::Float,0x0u},
    {"$textureTransform1",9u,373u,ScalarKind::Float,0x0u},
    {"$textureTransform1",10u,374u,ScalarKind::Float,0x0u},
    {"$textureTransform1",11u,375u,ScalarKind::Float,0x0u},
    {"$textureTransform1",12u,376u,ScalarKind::Float,0x0u},
    {"$textureTransform1",13u,377u,ScalarKind::Float,0x0u},
    {"$textureTransform1",14u,378u,ScalarKind::Float,0x0u},
    {"$textureTransform1",15u,379u,ScalarKind::Float,0x0u},
    {"$textureCoordinate1",0u,380u,ScalarKind::Float,0x0u},
    {"$textureCoordinate1",1u,381u,ScalarKind::Float,0x0u},
    {"$textureCoordinate1",2u,382u,ScalarKind::Float,0x0u},
    {"$textureCoordinate1",3u,383u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,384u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,385u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,386u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,387u,ScalarKind::Float,0x0u},
    {"$textureTransform2",0u,388u,ScalarKind::Float,0x0u},
    {"$textureTransform2",1u,389u,ScalarKind::Float,0x0u},
    {"$textureTransform2",2u,390u,ScalarKind::Float,0x0u},
    {"$textureTransform2",3u,391u,ScalarKind::Float,0x0u},
    {"$textureTransform2",4u,392u,ScalarKind::Float,0x0u},
    {"$textureTransform2",5u,393u,ScalarKind::Float,0x0u},
    {"$textureTransform2",6u,394u,ScalarKind::Float,0x0u},
    {"$textureTransform2",7u,395u,ScalarKind::Float,0x0u},
    {"$textureTransform2",8u,396u,ScalarKind::Float,0x0u},
    {"$textureTransform2",9u,397u,ScalarKind::Float,0x0u},
    {"$textureTransform2",10u,398u,ScalarKind::Float,0x0u},
    {"$textureTransform2",11u,399u,ScalarKind::Float,0x0u},
    {"$textureTransform2",12u,400u,ScalarKind::Float,0x0u},
    {"$textureTransform2",13u,401u,ScalarKind::Float,0x0u},
    {"$textureTransform2",14u,402u,ScalarKind::Float,0x0u},
    {"$textureTransform2",15u,403u,ScalarKind::Float,0x0u},
    {"$textureCoordinate2",0u,404u,ScalarKind::Float,0x0u},
    {"$textureCoordinate2",1u,405u,ScalarKind::Float,0x0u},
    {"$textureCoordinate2",2u,406u,ScalarKind::Float,0x0u},
    {"$textureCoordinate2",3u,407u,ScalarKind::Float,0x0u},
    {"$textureTransformMode2",0u,408u,ScalarKind::Float,0x0u},
    {"$textureTransformMode2",1u,409u,ScalarKind::Float,0x0u},
    {"$textureTransformMode2",2u,410u,ScalarKind::Float,0x0u},
    {"$textureTransformMode2",3u,411u,ScalarKind::Float,0x0u},
    {"$textureTransform3",0u,412u,ScalarKind::Float,0x0u},
    {"$textureTransform3",1u,413u,ScalarKind::Float,0x0u},
    {"$textureTransform3",2u,414u,ScalarKind::Float,0x0u},
    {"$textureTransform3",3u,415u,ScalarKind::Float,0x0u},
    {"$textureTransform3",4u,416u,ScalarKind::Float,0x0u},
    {"$textureTransform3",5u,417u,ScalarKind::Float,0x0u},
    {"$textureTransform3",6u,418u,ScalarKind::Float,0x0u},
    {"$textureTransform3",7u,419u,ScalarKind::Float,0x0u},
    {"$textureTransform3",8u,420u,ScalarKind::Float,0x0u},
    {"$textureTransform3",9u,421u,ScalarKind::Float,0x0u},
    {"$textureTransform3",10u,422u,ScalarKind::Float,0x0u},
    {"$textureTransform3",11u,423u,ScalarKind::Float,0x0u},
    {"$textureTransform3",12u,424u,ScalarKind::Float,0x0u},
    {"$textureTransform3",13u,425u,ScalarKind::Float,0x0u},
    {"$textureTransform3",14u,426u,ScalarKind::Float,0x0u},
    {"$textureTransform3",15u,427u,ScalarKind::Float,0x0u},
    {"$textureCoordinate3",0u,428u,ScalarKind::Float,0x0u},
    {"$textureCoordinate3",1u,429u,ScalarKind::Float,0x0u},
    {"$textureCoordinate3",2u,430u,ScalarKind::Float,0x0u},
    {"$textureCoordinate3",3u,431u,ScalarKind::Float,0x0u},
    {"$textureTransformMode3",0u,432u,ScalarKind::Float,0x0u},
    {"$textureTransformMode3",1u,433u,ScalarKind::Float,0x0u},
    {"$textureTransformMode3",2u,434u,ScalarKind::Float,0x0u},
    {"$textureTransformMode3",3u,435u,ScalarKind::Float,0x0u},
    {"$textureTransform4",0u,436u,ScalarKind::Float,0x0u},
    {"$textureTransform4",1u,437u,ScalarKind::Float,0x0u},
    {"$textureTransform4",2u,438u,ScalarKind::Float,0x0u},
    {"$textureTransform4",3u,439u,ScalarKind::Float,0x0u},
    {"$textureTransform4",4u,440u,ScalarKind::Float,0x0u},
    {"$textureTransform4",5u,441u,ScalarKind::Float,0x0u},
    {"$textureTransform4",6u,442u,ScalarKind::Float,0x0u},
    {"$textureTransform4",7u,443u,ScalarKind::Float,0x0u},
    {"$textureTransform4",8u,444u,ScalarKind::Float,0x0u},
    {"$textureTransform4",9u,445u,ScalarKind::Float,0x0u},
    {"$textureTransform4",10u,446u,ScalarKind::Float,0x0u},
    {"$textureTransform4",11u,447u,ScalarKind::Float,0x0u},
    {"$textureTransform4",12u,448u,ScalarKind::Float,0x0u},
    {"$textureTransform4",13u,449u,ScalarKind::Float,0x0u},
    {"$textureTransform4",14u,450u,ScalarKind::Float,0x0u},
    {"$textureTransform4",15u,451u,ScalarKind::Float,0x0u},
    {"$textureCoordinate4",0u,452u,ScalarKind::Float,0x0u},
    {"$textureCoordinate4",1u,453u,ScalarKind::Float,0x0u},
    {"$textureCoordinate4",2u,454u,ScalarKind::Float,0x0u},
    {"$textureCoordinate4",3u,455u,ScalarKind::Float,0x0u},
    {"$textureTransformMode4",0u,456u,ScalarKind::Float,0x0u},
    {"$textureTransformMode4",1u,457u,ScalarKind::Float,0x0u},
    {"$textureTransformMode4",2u,458u,ScalarKind::Float,0x0u},
    {"$textureTransformMode4",3u,459u,ScalarKind::Float,0x0u},
    {"$textureTransform5",0u,460u,ScalarKind::Float,0x0u},
    {"$textureTransform5",1u,461u,ScalarKind::Float,0x0u},
    {"$textureTransform5",2u,462u,ScalarKind::Float,0x0u},
    {"$textureTransform5",3u,463u,ScalarKind::Float,0x0u},
    {"$textureTransform5",4u,464u,ScalarKind::Float,0x0u},
    {"$textureTransform5",5u,465u,ScalarKind::Float,0x0u},
    {"$textureTransform5",6u,466u,ScalarKind::Float,0x0u},
    {"$textureTransform5",7u,467u,ScalarKind::Float,0x0u},
    {"$textureTransform5",8u,468u,ScalarKind::Float,0x0u},
    {"$textureTransform5",9u,469u,ScalarKind::Float,0x0u},
    {"$textureTransform5",10u,470u,ScalarKind::Float,0x0u},
    {"$textureTransform5",11u,471u,ScalarKind::Float,0x0u},
    {"$textureTransform5",12u,472u,ScalarKind::Float,0x0u},
    {"$textureTransform5",13u,473u,ScalarKind::Float,0x0u},
    {"$textureTransform5",14u,474u,ScalarKind::Float,0x0u},
    {"$textureTransform5",15u,475u,ScalarKind::Float,0x0u},
    {"$textureCoordinate5",0u,476u,ScalarKind::Float,0x0u},
    {"$textureCoordinate5",1u,477u,ScalarKind::Float,0x0u},
    {"$textureCoordinate5",2u,478u,ScalarKind::Float,0x0u},
    {"$textureCoordinate5",3u,479u,ScalarKind::Float,0x0u},
    {"$textureTransformMode5",0u,480u,ScalarKind::Float,0x0u},
    {"$textureTransformMode5",1u,481u,ScalarKind::Float,0x0u},
    {"$textureTransformMode5",2u,482u,ScalarKind::Float,0x0u},
    {"$textureTransformMode5",3u,483u,ScalarKind::Float,0x0u},
    {"$textureTransform6",0u,484u,ScalarKind::Float,0x0u},
    {"$textureTransform6",1u,485u,ScalarKind::Float,0x0u},
    {"$textureTransform6",2u,486u,ScalarKind::Float,0x0u},
    {"$textureTransform6",3u,487u,ScalarKind::Float,0x0u},
    {"$textureTransform6",4u,488u,ScalarKind::Float,0x0u},
    {"$textureTransform6",5u,489u,ScalarKind::Float,0x0u},
    {"$textureTransform6",6u,490u,ScalarKind::Float,0x0u},
    {"$textureTransform6",7u,491u,ScalarKind::Float,0x0u},
    {"$textureTransform6",8u,492u,ScalarKind::Float,0x0u},
    {"$textureTransform6",9u,493u,ScalarKind::Float,0x0u},
    {"$textureTransform6",10u,494u,ScalarKind::Float,0x0u},
    {"$textureTransform6",11u,495u,ScalarKind::Float,0x0u},
    {"$textureTransform6",12u,496u,ScalarKind::Float,0x0u},
    {"$textureTransform6",13u,497u,ScalarKind::Float,0x0u},
    {"$textureTransform6",14u,498u,ScalarKind::Float,0x0u},
    {"$textureTransform6",15u,499u,ScalarKind::Float,0x0u},
    {"$textureCoordinate6",0u,500u,ScalarKind::Float,0x0u},
    {"$textureCoordinate6",1u,501u,ScalarKind::Float,0x0u},
    {"$textureCoordinate6",2u,502u,ScalarKind::Float,0x0u},
    {"$textureCoordinate6",3u,503u,ScalarKind::Float,0x0u},
    {"$textureTransformMode6",0u,504u,ScalarKind::Float,0x0u},
    {"$textureTransformMode6",1u,505u,ScalarKind::Float,0x0u},
    {"$textureTransformMode6",2u,506u,ScalarKind::Float,0x0u},
    {"$textureTransformMode6",3u,507u,ScalarKind::Float,0x0u},
    {"$textureTransform7",0u,508u,ScalarKind::Float,0x0u},
    {"$textureTransform7",1u,509u,ScalarKind::Float,0x0u},
    {"$textureTransform7",2u,510u,ScalarKind::Float,0x0u},
    {"$textureTransform7",3u,511u,ScalarKind::Float,0x0u},
    {"$textureTransform7",4u,512u,ScalarKind::Float,0x0u},
    {"$textureTransform7",5u,513u,ScalarKind::Float,0x0u},
    {"$textureTransform7",6u,514u,ScalarKind::Float,0x0u},
    {"$textureTransform7",7u,515u,ScalarKind::Float,0x0u},
    {"$textureTransform7",8u,516u,ScalarKind::Float,0x0u},
    {"$textureTransform7",9u,517u,ScalarKind::Float,0x0u},
    {"$textureTransform7",10u,518u,ScalarKind::Float,0x0u},
    {"$textureTransform7",11u,519u,ScalarKind::Float,0x0u},
    {"$textureTransform7",12u,520u,ScalarKind::Float,0x0u},
    {"$textureTransform7",13u,521u,ScalarKind::Float,0x0u},
    {"$textureTransform7",14u,522u,ScalarKind::Float,0x0u},
    {"$textureTransform7",15u,523u,ScalarKind::Float,0x0u},
    {"$textureCoordinate7",0u,524u,ScalarKind::Float,0x0u},
    {"$textureCoordinate7",1u,525u,ScalarKind::Float,0x0u},
    {"$textureCoordinate7",2u,526u,ScalarKind::Float,0x0u},
    {"$textureCoordinate7",3u,527u,ScalarKind::Float,0x0u},
    {"$textureTransformMode7",0u,528u,ScalarKind::Float,0x0u},
    {"$textureTransformMode7",1u,529u,ScalarKind::Float,0x0u},
    {"$textureTransformMode7",2u,530u,ScalarKind::Float,0x0u},
    {"$textureTransformMode7",3u,531u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms97[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms98[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms99[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms100[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms101[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms102[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms103[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms104[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms105[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms106[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms107[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms108[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms109[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms110[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms111[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const UniformBinding uniforms112[] = {
    {"$textureFactor",0u,0u,ScalarKind::Float,0x0u},
    {"$textureFactor",1u,1u,ScalarKind::Float,0x0u},
    {"$textureFactor",2u,2u,ScalarKind::Float,0x0u},
    {"$textureFactor",3u,3u,ScalarKind::Float,0x0u},
    {"$texturePresent0",0u,4u,ScalarKind::Float,0x0u},
    {"$texturePresent0",1u,5u,ScalarKind::Float,0x0u},
    {"$texturePresent0",2u,6u,ScalarKind::Float,0x0u},
    {"$texturePresent0",3u,7u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",0u,8u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",1u,9u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",2u,10u,ScalarKind::Float,0x0u},
    {"$textureTransformMode0",3u,11u,ScalarKind::Float,0x0u},
    {"$texturePresent1",0u,12u,ScalarKind::Float,0x0u},
    {"$texturePresent1",1u,13u,ScalarKind::Float,0x0u},
    {"$texturePresent1",2u,14u,ScalarKind::Float,0x0u},
    {"$texturePresent1",3u,15u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",0u,16u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",1u,17u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",2u,18u,ScalarKind::Float,0x0u},
    {"$textureTransformMode1",3u,19u,ScalarKind::Float,0x0u},
};
const std::uint32_t m0p0defaults[] = {
    0x0u,
};
const std::uint32_t m0p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m0p3defaults[] = {
    0x0u,
};
const std::uint32_t m0p4defaults[] = {
    0x0u,
};
const std::uint32_t m0p5defaults[] = {
    0x0u,
};
const std::uint32_t m0p6defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m0p7sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m0p8defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m0p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m0p10defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m0p11defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m0p12defaults[] = {
    0x0u,
};
const std::uint32_t m0p13defaults[] = {
    0x0u,
};
const std::uint32_t m0p14defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m0p15defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m0p16defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m0p17defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m0p18defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m0p19defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m0p20defaults[] = {
    0x0u,
};
const std::uint32_t m0p21defaults[] = {
    0x0u,
};
const std::uint32_t m0p23defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m0p24defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m0p27defaults[] = {
    0x0u,
};
const std::uint32_t m0p28defaults[] = {
    0x0u,
};
const std::uint32_t m0p29defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const SamplerPropertyBinding m0p30sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m0p31sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m0p32sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding xboxDepthSampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,3u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,3u,ScalarKind::Integer}},
    {gpu::SamplerProperty::BorderColour,{"",0u,0xffffffffu,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,2u,ScalarKind::Integer}},
};
const SamplerPropertyBinding xboxRainSampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0u,ScalarKind::Integer}},
};
const SamplerPropertyBinding xboxVolumeSampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressW,{"",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding xboxMaskSampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,3u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,3u,ScalarKind::Integer}},
    {gpu::SamplerProperty::BorderColour,{"",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,2u,ScalarKind::Integer}},
};
const SamplerPropertyBinding xboxEnvironmentSampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,2u,ScalarKind::Integer}},
};
const SamplerPropertyBinding xboxNormalSampler[] = {
    {gpu::SamplerProperty::AddressU,{"BaseAddressU",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"BaseAddressV",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,2u,ScalarKind::Integer}},
};
const SamplerPropertyBinding xboxMiscSampler[] = {
    {gpu::SamplerProperty::AddressU,{"BaseAddressU",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"BaseAddressV",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,2u,ScalarKind::Integer}},
};
const ParameterDesc material0parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m0p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m0p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m0p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m0p4defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m0p5defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m0p6defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m0p7sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m0p8defaults,"",{}},
    {"LocalEyePos","LOCALEYEPOS",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m0p9defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m0p10defaults,"",{}},
    {"WorldView","WORLDVIEW",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m0p11defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m0p12defaults,"",{}},
    {"AmbientCoeff","AMBIENTCOEFF",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m0p13defaults,"",{}},
    {"DiffuseMin","DIFFUSEMIN",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m0p14defaults,"",{}},
    {"DiffuseRange","DIFFUSERANGE",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m0p15defaults,"",{}},
    {"SpecularMin","SPECULARMIN",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m0p16defaults,"",{}},
    {"SpecularRange","SPECULARRANGE",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m0p17defaults,"",{}},
    {"EnvmapMin","ENVMAPMIN",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m0p18defaults,"",{}},
    {"EnvmapRange","ENVMAPANGE",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m0p19defaults,"",{}},
    {"EnvmapPower","ENVMAPPOWER",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m0p20defaults,"",{}},
    {"SpecularPower","SPECULARPOWER",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m0p21defaults,"",{}},
    {"EnvMapTex","EnvMapTexture",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"LocalColourMatrix","LOCALCOLOURMATRIX",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m0p23defaults,"",{}},
    {"LocalDirectionMatrix","LOCALDIRECTIONMATRIX",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m0p24defaults,"",{}},
    {"ShadowMap","SHADOWMAP",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"ShadowColorMap","SHADOWCOLORMAP",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"InvShadowStrength","INVSHADOWSTRENGTH",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m0p27defaults,"",{}},
    {"ShadowMapScale","SHADOWMAPSCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m0p28defaults,"",{}},
    {"ShadowTransform","SHADOWTRANSFORM",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m0p29defaults,"",{}},
    {"envmap_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"EnvMapTex",m0p30sampler},
    {"shadow_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ShadowMap",m0p31sampler},
    {"shadow_color_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ShadowColorMap",m0p32sampler},
    {"MetallicScale","METALLICSCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"SpecularHotSpot","SPECULARHOTSPOT",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowColour","CARSHADOWCOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"DoCarShadowMap","SHADOWMAP_CAR_SHADOW_ENABLED",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ShadowMapEnabled","SHADOWMAP_ENABLED",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ShadowMapBias","SHADOWMAP_BIAS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapScaleX","SHADOWMAP_SCALE_X",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapScaleY","SHADOWMAP_SCALE_Y",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"RVMWorldBrightness","RVM_WORLD_BRIGHTNESS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"Desaturation","DESATURATION",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"Coeffs0","CURVE_COEFFS_0",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"Coeffs1","CURVE_COEFFS_1",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"Coeffs2","CURVE_COEFFS_2",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"Coeffs3","CURVE_COEFFS_3",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"CombinedBrightness","COMBINED_BRIGHTNESS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"VolumeMapTexture","VolumeMapTexture",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"normalmap","NormalMapTexture",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"MiscMap1Texture","MISCMAP1",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"XboxShadowSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ShadowMap",xboxDepthSampler},
    {"XboxShadowMaskSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ShadowColorMap",xboxMaskSampler},
    {"XboxVolumeSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"VolumeMapTexture",xboxVolumeSampler},
    {"XboxEnvironmentSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"EnvMapTex",xboxEnvironmentSampler},
    {"XboxNormalSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"normalmap",xboxNormalSampler},
    {"XboxMiscSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"MiscMap1Texture",xboxMiscSampler},
    {"BaseAddressU","BASEADDRESSU",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressV","BASEADDRESSV",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"XboxDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",xboxNormalSampler},
};
const PipelineBinding m0t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material0technique0passes[] = {
    {"p0",0u,1u,m0t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m0t1p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material0technique1passes[] = {
    {"p0",2u,3u,m0t1p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m0t2p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material0technique2passes[] = {
    {"p0",2u,4u,m0t2p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m0t3p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material0technique3passes[] = {
    {"p0",2u,5u,m0t3p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m0t4p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material0technique4passes[] = {
    {"p0",2u,6u,m0t4p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m0t5p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material0technique5passes[] = {
    {"p0",2u,7u,m0t5p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m0t6p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m0t6p0samplers[] = {
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const TextureBinding m0t6p0textures[] = {
    {16u,"diffusemap",false},
    {17u,"EnvMapTex",false},
};
const SceneBinding m0t6p0scene[] = {
    {SceneProperty::Lighting,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::VertexColour,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::SpecularEnabled,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::AmbientColour,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureProjection,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureProjection,1u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,1u,0u,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material0technique6passes[] = {
    {"p0",95u,97u,m0t6p0pipeline,m0t6p0samplers,m0t6p0textures,m0t6p0scene,true,SurfaceVertexLayout::PositionNormalColourUv2},
};
const PipelineBinding m0t7p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m0t7p0samplers[] = {
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const TextureBinding m0t7p0textures[] = {
    {16u,"diffusemap",false},
};
const SceneBinding m0t7p0scene[] = {
    {SceneProperty::Lighting,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::VertexColour,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::SpecularEnabled,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::AmbientColour,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureProjection,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,1u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,2u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,3u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,4u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,5u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,6u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,7u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,8u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,9u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,10u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,11u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,12u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,13u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,14u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,15u,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material0technique7passes[] = {
    {"p0",95u,98u,m0t7p0pipeline,m0t7p0samplers,m0t7p0textures,m0t7p0scene,true,SurfaceVertexLayout::PositionNormalColourUv2},
};
const TechniqueDesc material0techniques[] = {
    {"car",1,0,material0technique0passes},
    {"car",3,1,material0technique1passes},
    {"car",3,2,material0technique2passes},
    {"car",3,3,material0technique3passes},
    {"car",3,4,material0technique4passes},
    {"car",3,5,material0technique5passes},
    {"car_fixed_envmap",0,0,material0technique6passes},
    {"car_no_env_fixed",0,0,material0technique7passes},
};
const std::uint32_t m1p0defaults[] = {
    0x0u,
};
const std::uint32_t m1p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m1p3defaults[] = {
    0x0u,
};
const std::uint32_t m1p4defaults[] = {
    0x0u,
};
const std::uint32_t m1p5defaults[] = {
    0x0u,
};
const std::uint32_t m1p6defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m1p7sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m1p8defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m1p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m1p10defaults[] = {
    0x0u,
};
const ParameterDesc material1parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m1p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m1p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m1p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m1p4defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m1p5defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m1p6defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m1p7sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m1p8defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m1p9defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m1p10defaults,"",{}},
};
const PipelineBinding m1t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material1technique0passes[] = {
    {"p0",8u,9u,m1t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material1techniques[] = {
    {"car",1,0,material1technique0passes},
};
const std::uint32_t m2p0defaults[] = {
    0x0u,
};
const std::uint32_t m2p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m2p3defaults[] = {
    0x0u,
};
const std::uint32_t m2p4defaults[] = {
    0x0u,
};
const std::uint32_t m2p5defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m2p6sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::LodBias,{"",0u,0xbf800000u,ScalarKind::Float}},
};
const std::uint32_t m2p7defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m2p8defaults[] = {
    0x0u,
};
const ParameterDesc material2parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m2p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m2p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m2p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m2p4defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m2p5defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m2p6sampler},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m2p7defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m2p8defaults,"",{}},
};
const PipelineBinding m2t0p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material2technique0passes[] = {
    {"p0",10u,11u,m2t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material2techniques[] = {
    {"depth_technique_noalpha",1,0,material2technique0passes},
};
const std::uint32_t m3p0defaults[] = {
    0x0u,
};
const std::uint32_t m3p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m3p3defaults[] = {
    0x0u,
};
const std::uint32_t m3p4defaults[] = {
    0x0u,
};
const std::uint32_t m3p5defaults[] = {
    0x0u,
};
const std::uint32_t m3p6defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m3p7sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m3p8defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m3p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m3p10defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m3p11defaults[] = {
    0x0u,
};
const std::uint32_t m3p12defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const ParameterDesc material3parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m3p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m3p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m3p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m3p4defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m3p5defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m3p6defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m3p7sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m3p8defaults,"",{}},
    {"TextureOffset","TEXTUREOFFSET",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m3p9defaults,"",{}},
    {"TextureOffsetMatrix","TEXTUREOFFSETMATRIX",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m3p10defaults,"",{}},
    {"FEColorWriteFlag","FECOLORWRITEFLAG",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m3p11defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m3p12defaults,"",{}},
    {"DiffuseColour","DIFFUSECOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"Brightness","STANDARD_BRIGHTNESS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"BaseAddressU","BASEADDRESSU",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressV","BASEADDRESSV",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"XboxDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",xboxNormalSampler},
    {"XboxStandardMaskSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"femaskmap",xboxNormalSampler},
    {"femaskmap","FEMaskMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
};
const PipelineBinding m3t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"FEColorWriteFlag",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m3t0p0samplers[] = {
    {16u,gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const TextureBinding m3t0p0textures[] = {
    {16u,"diffusemap",false},
};
const SceneBinding m3t0p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,1u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,2u,0u,{"",0u,0x2u,ScalarKind::Integer}},
};
const PassDesc material3technique0passes[] = {
    {"p0",12u,13u,m3t0p0pipeline,m3t0p0samplers,m3t0p0textures,m3t0p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m3t1p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"FEColorWriteFlag",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m3t1p0samplers[] = {
    {16u,gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const TextureBinding m3t1p0textures[] = {
    {16u,"diffusemap",false},
};
const SceneBinding m3t1p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureProjection,0u,0u,{"",0u,0x3u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,0u,{"TextureOffsetMatrix",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,1u,{"TextureOffsetMatrix",1u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,2u,{"TextureOffsetMatrix",2u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,3u,{"TextureOffsetMatrix",3u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,4u,{"TextureOffsetMatrix",4u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,5u,{"TextureOffsetMatrix",5u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,6u,{"TextureOffsetMatrix",6u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,7u,{"TextureOffsetMatrix",7u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,8u,{"TextureOffsetMatrix",8u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,9u,{"TextureOffsetMatrix",9u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,10u,{"TextureOffsetMatrix",10u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,11u,{"TextureOffsetMatrix",11u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,12u,{"TextureOffsetMatrix",12u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,13u,{"TextureOffsetMatrix",13u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,14u,{"TextureOffsetMatrix",14u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,15u,{"TextureOffsetMatrix",15u,0x0u,ScalarKind::Float}},
    {SceneProperty::Lighting,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material3technique1passes[] = {
    {"p0",95u,99u,m3t1p0pipeline,m3t1p0samplers,m3t1p0textures,m3t1p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material3techniques[] = {
    {"world",1,0,material3technique0passes},
    {"world_fixed",0,0,material3technique1passes},
};
const std::uint32_t m4p0defaults[] = {
    0x0u,
};
const std::uint32_t m4p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m4p3defaults[] = {
    0x0u,
};
const std::uint32_t m4p4defaults[] = {
    0x0u,
};
const std::uint32_t m4p5defaults[] = {
    0x0u,
};
const std::uint32_t m4p6defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m4p7sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m4p8defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m4p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m4p10defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m4p12sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const ParameterDesc material4parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m4p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m4p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m4p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m4p4defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m4p5defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m4p6defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m4p7sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m4p8defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m4p9defaults,"",{}},
    {"FEColorWriteFlag","FECOLORWRITEFLAG",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m4p10defaults,"",{}},
    {"femaskmap","FEMaskMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"samp_mask","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"femaskmap",m4p12sampler},
};
const PipelineBinding m4t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0x7u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m4t0p0samplers[] = {
    {16u,gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
};
const SceneBinding m4t0p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,1u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,2u,0u,{"",0u,0x2u,ScalarKind::Integer}},
};
const PassDesc material4technique0passes[] = {
    {"p0",14u,15u,m4t0p0pipeline,m4t0p0samplers,{},m4t0p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m4t1p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"FEColorWriteFlag",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m4t1p0samplers[] = {
    {16u,gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {17u,gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {17u,gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const TextureBinding m4t1p0textures[] = {
    {16u,"diffusemap",false},
    {17u,"femaskmap",false},
};
const SceneBinding m4t1p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,1u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,2u,0u,{"",0u,0x2u,ScalarKind::Integer}},
    {SceneProperty::Lighting,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material4technique1passes[] = {
    {"p0",95u,100u,m4t1p0pipeline,m4t1p0samplers,m4t1p0textures,m4t1p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material4techniques[] = {
    {"world",1,0,material4technique0passes},
    {"world_fixed",0,0,material4technique1passes},
};
const std::uint32_t m5p0defaults[] = {
    0x0u,
};
const std::uint32_t m5p1defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m5p2defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m5p7defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m5p8defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m5p9sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m5p10sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m5p11sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m5p12sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const ParameterDesc material5parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m5p0defaults,"",{}},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m5p1defaults,"",{}},
    {"FilterWeights","FILTERWEIGHTS",ParameterKind::Vector,ScalarKind::Float,1u,4u,4u,false,m5p2defaults,"",{}},
    {"FilterTexture0","FILTERTEXTURE0",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"FilterTexture1","FILTERTEXTURE1",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"FilterTexture2","FILTERTEXTURE2",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"FilterTexture3","FILTERTEXTURE3",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,false,m5p7defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m5p8defaults,"",{}},
    {"filter_sampler0","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"FilterTexture0",m5p9sampler},
    {"filter_sampler1","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"FilterTexture1",m5p10sampler},
    {"filter_sampler2","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"FilterTexture2",m5p11sampler},
    {"filter_sampler3","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"FilterTexture3",m5p12sampler},
};
const PipelineBinding m5t0p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
};
const PipelineBinding m5t0p1pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
};
const PipelineBinding m5t0p2pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
};
const PipelineBinding m5t0p3pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
};
const PipelineBinding m5t0p4pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
};
const PipelineBinding m5t0p5pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material5technique0passes[] = {
    {"p0",16u,17u,m5t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p1",16u,18u,m5t0p1pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p2",16u,19u,m5t0p2pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p3",16u,20u,m5t0p3pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p4",16u,21u,m5t0p4pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p5",16u,22u,m5t0p5pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material5techniques[] = {
    {"filter",1,0,material5technique0passes},
};
const std::uint32_t m6p0defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m6p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m6p2defaults[] = {
    0x0u,
};
const std::uint32_t m6p3defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m6p4defaults[] = {
    0x0u,
};
const std::uint32_t m6p5defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m6p6defaults[] = {
    0x3f800000u,
    0x0u,
    0x0u,
};
const std::uint32_t m6p7defaults[] = {
    0x0u,
};
const std::uint32_t m6p8defaults[] = {
    0x0u,
};
const std::uint32_t m6p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m6p11defaults[] = {
    0x0u,
};
const std::uint32_t m6p12defaults[] = {
    0x0u,
};
const std::uint32_t m6p13defaults[] = {
    0x0u,
};
const std::uint32_t m6p14defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m6p15sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m6p16defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m6p17defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m6p18defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m6p19defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m6p20defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m6p21defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m6p22defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m6p23defaults[] = {
    0x0u,
};
const std::uint32_t m6p24defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m6p25defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m6p26defaults[] = {
    0x0u,
};
const std::uint32_t m6p27defaults[] = {
    0x0u,
};
const std::uint32_t m6p28defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const SamplerPropertyBinding m6p30sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const std::uint32_t m6p31defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m6p32defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const SamplerPropertyBinding m6p34sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::LodBias,{"",0u,0xbf800000u,ScalarKind::Float}},
};
const ParameterDesc material6parameters[] = {
    {"DiffuseColour","DIFFUSECOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m6p0defaults,"",{}},
    {"SpecularColour","SPECULARCOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m6p1defaults,"",{}},
    {"SpecularPower","SPECULARPOWER",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,true,m6p2defaults,"",{}},
    {"AmbientColour","AMBIENTCOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m6p3defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m6p4defaults,"",{}},
    {"LocalLightVec","LOCALLIGHTDIRVEC",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m6p5defaults,"",{}},
    {"WorldLightVec","WORLDLIGHTDIRVEC",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m6p6defaults,"",{}},
    {"FFAmbientColor","FFAMBIENTCOLOR",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m6p7defaults,"",{}},
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m6p8defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m6p9defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m6p11defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m6p12defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m6p13defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m6p14defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m6p15sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m6p16defaults,"",{}},
    {"Fog_Br_Plus_Bm","FOG_BR_PLUS_BM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m6p17defaults,"",{}},
    {"Fog_One_Over_BrBm","FOG_ONE_OVER_BRBM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m6p18defaults,"",{}},
    {"Fog_Const_1","FOG_CONST_1",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m6p19defaults,"",{}},
    {"Fog_Const_2","FOG_CONST_2",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m6p20defaults,"",{}},
    {"Fog_Const_3","FOG_CONST_3",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m6p21defaults,"",{}},
    {"SunColor","SUNCOLOR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m6p22defaults,"",{}},
    {"FogValue","FOGVALUE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,true,m6p23defaults,"",{}},
    {"LocalWorld","LOCALWORLD",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m6p24defaults,"",{}},
    {"LocalEyePos","LOCALEYEPOS",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m6p25defaults,"",{}},
    {"ShadowMapScale","SHADOWMAPSCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m6p26defaults,"",{}},
    {"InvShadowStrength","INVSHADOWSTRENGTH",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m6p27defaults,"",{}},
    {"ShadowTransform","SHADOWTRANSFORM",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m6p28defaults,"",{}},
    {"ShadowMap","SHADOWMAP",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"shadow_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ShadowMap",m6p30sampler},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m6p31defaults,"",{}},
    {"WorldView","WORLDVIEW",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m6p32defaults,"",{}},
    {"WindowReflection","WINDOWREFLECTION",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"reflected_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"WindowReflection",m6p34sampler},
    {"Fog_DistanceScale","FOG_DISTANCE_SCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"Brightness","STANDARD_BRIGHTNESS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapBias","SHADOWMAP_BIAS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapScaleX","SHADOWMAP_SCALE_X",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapScaleY","SHADOWMAP_SCALE_Y",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapEnabled","SHADOWMAP_ENABLED",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressU","BASEADDRESSU",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressV","BASEADDRESSV",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"XboxDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",xboxNormalSampler},
    {"XboxWindowSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"WindowReflection",xboxRainSampler},
    {"XboxShadowSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ShadowMap",xboxDepthSampler},
};
const PipelineBinding m6t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material6technique0passes[] = {
    {"p0",23u,24u,m6t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m6t1p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material6technique1passes[] = {
    {"p0",25u,26u,m6t1p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m6t2p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material6technique2passes[] = {
    {"p0",27u,28u,m6t2p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m6t3p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material6technique3passes[] = {
    {"p0",27u,29u,m6t3p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m6t4p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material6technique4passes[] = {
    {"p0",25u,30u,m6t4p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m6t5p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material6technique5passes[] = {
    {"p0",25u,31u,m6t5p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material6techniques[] = {
    {"world",1,0,material6technique0passes},
    {"world",3,1,material6technique1passes},
    {"world",3,2,material6technique2passes},
    {"world",3,3,material6technique3passes},
    {"world",3,4,material6technique4passes},
    {"world",3,5,material6technique5passes},
};
const std::uint32_t m7p0defaults[] = {
    0x0u,
};
const std::uint32_t m7p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m7p3defaults[] = {
    0x0u,
};
const std::uint32_t m7p4defaults[] = {
    0x0u,
};
const std::uint32_t m7p5defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m7p6sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::LodBias,{"",0u,0xbf800000u,ScalarKind::Float}},
};
const std::uint32_t m7p7defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m7p8defaults[] = {
    0x0u,
};
const ParameterDesc material7parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m7p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m7p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m7p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m7p4defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m7p5defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m7p6sampler},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m7p7defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m7p8defaults,"",{}},
};
const PipelineBinding m7t0p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material7technique0passes[] = {
    {"p0",10u,32u,m7t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material7techniques[] = {
    {"depth_technique_noalpha",1,0,material7technique0passes},
};
const std::uint32_t m8p0defaults[] = {
    0x0u,
};
const std::uint32_t m8p1defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m8p2defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m8p7defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m8p8defaults[] = {
    0x0u,
};
const std::uint32_t m8p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m8p10defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const SamplerPropertyBinding m8p11sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m8p12sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m8p13sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m8p14sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const ParameterDesc material8parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m8p0defaults,"",{}},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m8p1defaults,"",{}},
    {"FilterWeights","FILTERWEIGHTS",ParameterKind::Vector,ScalarKind::Float,1u,4u,4u,false,m8p2defaults,"",{}},
    {"FilterTexture0","FILTERTEXTURE0",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"FilterTexture1","FILTERTEXTURE1",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"FilterTexture2","FILTERTEXTURE2",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"FilterTexture3","FILTERTEXTURE3",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,false,m8p7defaults,"",{}},
    {"OverBrightOffset","OVERBRIGHTOFFSET",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m8p8defaults,"",{}},
    {"OverBrightGreyScale","OVERBRIGHTGREYSCALE",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m8p9defaults,"",{}},
    {"ScreenOffset","SCREENOFFSET",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m8p10defaults,"",{}},
    {"filter_sampler0","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"FilterTexture0",m8p11sampler},
    {"filter_sampler1","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"FilterTexture1",m8p12sampler},
    {"filter_sampler2","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"FilterTexture2",m8p13sampler},
    {"filter_sampler3","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"FilterTexture3",m8p14sampler},
};
const PipelineBinding m8t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
};
const SceneBinding m8t0p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,1u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,2u,0u,{"",0u,0x2u,ScalarKind::Integer}},
};
const PassDesc material8technique0passes[] = {
    {"pContrast",16u,33u,m8t0p0pipeline,{},{},m8t0p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material8techniques[] = {
    {"filter",1,0,material8technique0passes},
};
const std::uint32_t m9p0defaults[] = {
    0x0u,
};
const std::uint32_t m9p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m9p3defaults[] = {
    0x0u,
};
const std::uint32_t m9p4defaults[] = {
    0x0u,
};
const std::uint32_t m9p5defaults[] = {
    0x0u,
};
const std::uint32_t m9p6defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m9p7sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m9p8defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m9p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m9p10defaults[] = {
    0x0u,
};
const std::uint32_t m9p11defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const SamplerPropertyBinding m9p13sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
};
const SamplerPropertyBinding xboxParticleSampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0u,ScalarKind::Integer}},
};
const SamplerPropertyBinding xboxParticleClampSampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0u,ScalarKind::Integer}},
};
// Supplied particles.fx.o param18, file0x690: non-shared float4 initial value.
const std::uint32_t xboxBaseAlphaRefDefault[]={0u,0u,0u,0u};
const ParameterDesc material9parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m9p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m9p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m9p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m9p4defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m9p5defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m9p6defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m9p7sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m9p8defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m9p9defaults,"",{}},
    {"ShadowMapScale","SHADOWMAPSCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m9p10defaults,"",{}},
    {"ShadowTransform","SHADOWTRANSFORM",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m9p11defaults,"",{}},
    {"ShadowMap","SHADOWMAP",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"shadow_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ShadowMap",m9p13sampler},
    {"Brightness","STANDARD_BRIGHTNESS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"TextureOffset","TEXTUREOFFSET",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"LocalCenter","LOCALCENTER",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"BaseAlphaRef","BASEALPHAREF",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,xboxBaseAlphaRefDefault,"",{}},
    {"ShadowMapBias","SHADOWMAP_BIAS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapScaleX","SHADOWMAP_SCALE_X",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapScaleY","SHADOWMAP_SCALE_Y",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapEnabled","SHADOWMAP_ENABLED",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"DistortionBackground","",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"OpacityMap","OPACITYMAPTEXTURE",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"XboxDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",xboxParticleSampler},
    {"XboxBackgroundSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"DistortionBackground",xboxParticleClampSampler},
    {"XboxOpacitySampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"OpacityMap",xboxParticleClampSampler},
    {"XboxShadowSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ShadowMap",xboxDepthSampler},
};
const PipelineBinding m9t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0x7u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material9technique0passes[] = {
    {"p0",34u,35u,m9t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m9t1p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0x7u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material9technique1passes[] = {
    {"p0",36u,37u,m9t1p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m9t2p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0x7u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material9technique2passes[] = {
    {"p0",36u,38u,m9t2p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m9t3p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0x7u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m9t3p0samplers[] = {
    {16u,gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const TextureBinding m9t3p0textures[] = {
    {16u,"diffusemap",false},
};
const SceneBinding m9t3p0scene[] = {
    {SceneProperty::Lighting,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material9technique3passes[] = {
    {"p0",95u,101u,m9t3p0pipeline,m9t3p0samplers,m9t3p0textures,m9t3p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material9techniques[] = {
    {"world",1,0,material9technique0passes},
    {"world",3,1,material9technique1passes},
    {"world",3,4,material9technique2passes},
    {"world_fixed",0,0,material9technique3passes},
};
const std::uint32_t m10p2defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m10p3defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m10p4defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m10p5sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m10p6sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const ParameterDesc material10parameters[] = {
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"displacemap","DISPLACEMAP",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"raindropoffset","RAINDROPOFFSET",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m10p2defaults,"",{}},
    {"ScreenOffset","SCREENOFFSET",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m10p3defaults,"",{}},
    {"raindropalpha","RAINDROPALPHA",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m10p4defaults,"",{}},
    {"samp","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m10p5sampler},
    {"sampdisplace","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"displacemap",m10p6sampler},
};
const PipelineBinding m10t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0x7u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"",0u,0x4u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"",0u,0x5u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
};
const SceneBinding m10t0p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,1u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,2u,0u,{"",0u,0x2u,ScalarKind::Integer}},
};
const PassDesc material10technique0passes[] = {
    {"p0",39u,40u,m10t0p0pipeline,{},{},m10t0p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material10techniques[] = {
    {"filter",3,0,material10technique0passes},
};
const std::uint32_t m11p0defaults[] = {
    0x0u,
};
const std::uint32_t m11p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m11p3defaults[] = {
    0x0u,
};
const std::uint32_t m11p4defaults[] = {
    0x0u,
};
const std::uint32_t m11p5defaults[] = {
    0x0u,
};
const std::uint32_t m11p6defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m11p7sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m11p8defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m11p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m11p10defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m11p11defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const ParameterDesc material11parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m11p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m11p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m11p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m11p4defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m11p5defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m11p6defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m11p7sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m11p8defaults,"",{}},
    {"TextureOffset","TEXTUREOFFSET",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m11p9defaults,"",{}},
    {"TextureOffsetMatrix","TEXTUREOFFSETMATRIX",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m11p10defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m11p11defaults,"",{}},
};
const PipelineBinding m11t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0x7u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m11t0p0samplers[] = {
    {16u,gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const TextureBinding m11t0p0textures[] = {
    {16u,"diffusemap",false},
};
const SceneBinding m11t0p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureProjection,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,1u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureProjection,1u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,2u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureProjection,2u,0u,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material11technique0passes[] = {
    {"p0",12u,13u,m11t0p0pipeline,m11t0p0samplers,m11t0p0textures,m11t0p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m11t1p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0x7u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m11t1p0samplers[] = {
    {16u,gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const TextureBinding m11t1p0textures[] = {
    {16u,"diffusemap",false},
};
const SceneBinding m11t1p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureProjection,0u,0u,{"",0u,0x3u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,0u,{"TextureOffsetMatrix",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,1u,{"TextureOffsetMatrix",1u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,2u,{"TextureOffsetMatrix",2u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,3u,{"TextureOffsetMatrix",3u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,4u,{"TextureOffsetMatrix",4u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,5u,{"TextureOffsetMatrix",5u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,6u,{"TextureOffsetMatrix",6u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,7u,{"TextureOffsetMatrix",7u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,8u,{"TextureOffsetMatrix",8u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,9u,{"TextureOffsetMatrix",9u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,10u,{"TextureOffsetMatrix",10u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,11u,{"TextureOffsetMatrix",11u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,12u,{"TextureOffsetMatrix",12u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,13u,{"TextureOffsetMatrix",13u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,14u,{"TextureOffsetMatrix",14u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,15u,{"TextureOffsetMatrix",15u,0x0u,ScalarKind::Float}},
    {SceneProperty::Lighting,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material11technique1passes[] = {
    {"p0",95u,102u,m11t1p0pipeline,m11t1p0samplers,m11t1p0textures,m11t1p0scene,true,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material11techniques[] = {
    {"world",1,0,material11technique0passes},
    {"world_fixed",0,0,material11technique1passes},
};
const std::uint32_t m12p0defaults[] = {
    0x0u,
};
const std::uint32_t m12p1defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m12p5defaults[] = {
    0x0u,
};
const std::uint32_t m12p6defaults[] = {
    0x0u,
};
const std::uint32_t m12p7defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m12p8defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m12p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const SamplerPropertyBinding m12p10sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m12p11sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m12p12sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const ParameterDesc material12parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m12p0defaults,"",{}},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m12p1defaults,"",{}},
    {"gainmap","GAINMAP",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"rampmap","RAMPMAP",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"FilterBlend","FILTERBLEND",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m12p5defaults,"",{}},
    {"SaturationScale","SATURATIONSCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m12p6defaults,"",{}},
    {"TintColor","TINTCOLOR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m12p7defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,false,m12p8defaults,"",{}},
    {"ScreenOffset","SCREENOFFSET",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m12p9defaults,"",{}},
    {"samp","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m12p10sampler},
    {"samp_gainmap","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"gainmap",m12p11sampler},
    {"samp_rampmap","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"rampmap",m12p12sampler},
};
const PipelineBinding m12t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0xfu,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
};
const PipelineBinding m12t0p1pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0xfu,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
};
const PipelineBinding m12t0p2pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0xfu,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material12technique0passes[] = {
    {"p0",41u,42u,m12t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p1",41u,43u,m12t0p1pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p2",41u,44u,m12t0p2pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m12t1p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0xfu,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
};
const PipelineBinding m12t1p1pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0xfu,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material12technique1passes[] = {
    {"p0",41u,45u,m12t1p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p1",41u,46u,m12t1p1pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material12techniques[] = {
    {"filter",1,0,material12technique0passes},
    {"filter",1,0,material12technique1passes},
};
const std::uint32_t m13p0defaults[] = {
    0x0u,
};
const std::uint32_t m13p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m13p3defaults[] = {
    0x0u,
};
const std::uint32_t m13p4defaults[] = {
    0x0u,
};
const std::uint32_t m13p5defaults[] = {
    0x0u,
};
const std::uint32_t m13p6defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m13p7sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m13p8defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m13p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m13p10defaults[] = {
    0x0u,
};
const std::uint32_t m13p11defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m13p12defaults[] = {
    0x0u,
};
const ParameterDesc material13parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m13p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m13p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m13p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m13p4defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m13p5defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m13p6defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m13p7sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m13p8defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m13p9defaults,"",{}},
    {"ffSkyColor","FFSKYCOLOR",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m13p10defaults,"",{}},
    {"ShadowColor","SHADOWCURRENTGEN_COLOR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m13p11defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m13p12defaults,"",{}},
};
const PipelineBinding m13t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material13technique0passes[] = {
    {"p0",47u,48u,m13t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m13t1p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0x7u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m13t1p0samplers[] = {
    {16u,gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const TextureBinding m13t1p0textures[] = {
    {16u,"diffusemap",false},
};
const SceneBinding m13t1p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureProjection,0u,0u,{"",0u,0x3u,ScalarKind::Integer}},
    {SceneProperty::TextureFactor,0u,0u,{"ffSkyColor",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material13technique1passes[] = {
    {"p0",95u,103u,m13t1p0pipeline,m13t1p0samplers,m13t1p0textures,m13t1p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material13techniques[] = {
    {"world",1,0,material13technique0passes},
    {"world_fixed",0,0,material13technique1passes},
};
const std::uint32_t m14p0defaults[] = {
    0x0u,
};
const std::uint32_t m14p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const ParameterDesc material14parameters[] = {
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m14p0defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m14p1defaults,"",{}},
};
const PipelineBinding m14t0p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material14technique0passes[] = {
    {"p0",10u,32u,m14t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material14techniques[] = {
    {"depth_technique_noalpha",1,0,material14technique0passes},
};
const std::uint32_t m15p0defaults[] = {
    0x0u,
};
const std::uint32_t m15p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const ParameterDesc material15parameters[] = {
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m15p0defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m15p1defaults,"",{}},
};
const PipelineBinding m15t0p0pipeline[] = {
    {gpu::PipelineProperty::AlphaTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material15technique0passes[] = {
    {"p0",49u,50u,m15t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material15techniques[] = {
    {"world",1,0,material15technique0passes},
};
const std::uint32_t m16p0defaults[] = {
    0x0u,
};
const std::uint32_t m16p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m16p3defaults[] = {
    0x0u,
};
const std::uint32_t m16p4defaults[] = {
    0x0u,
};
const std::uint32_t m16p5defaults[] = {
    0x0u,
};
const std::uint32_t m16p6defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m16p7sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m16p8defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m16p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m16p10defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m16p11defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m16p12defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m16p13defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m16p14defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m16p15defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m16p16defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m16p17defaults[] = {
    0x0u,
};
const std::uint32_t m16p18defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m16p19defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m16p20defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m16p21defaults[] = {
    0x0u,
};
const ParameterDesc material16parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m16p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m16p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m16p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m16p4defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m16p5defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m16p6defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m16p7sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m16p8defaults,"",{}},
    {"TextureOffset","TEXTUREOFFSET",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m16p9defaults,"",{}},
    {"TextureOffsetMatrix","TEXTUREOFFSETMATRIX",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m16p10defaults,"",{}},
    {"Fog_Br_Plus_Bm","FOG_BR_PLUS_BM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m16p11defaults,"",{}},
    {"Fog_One_Over_BrBm","FOG_ONE_OVER_BRBM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m16p12defaults,"",{}},
    {"Fog_Const_1","FOG_CONST_1",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m16p13defaults,"",{}},
    {"Fog_Const_2","FOG_CONST_2",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m16p14defaults,"",{}},
    {"Fog_Const_3","FOG_CONST_3",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m16p15defaults,"",{}},
    {"SunColor","SUNCOLOR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m16p16defaults,"",{}},
    {"FogValue","FOGVALUE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,true,m16p17defaults,"",{}},
    {"LocalWorld","LOCALWORLD",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m16p18defaults,"",{}},
    {"LocalEyePos","LOCALEYEPOS",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m16p19defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m16p20defaults,"",{}},
    {"ffSkyColor","FFSKYCOLOR",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m16p21defaults,"",{}},
};
const PipelineBinding m16t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0xfu,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m16t0p0samplers[] = {
    {16u,gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const TextureBinding m16t0p0textures[] = {
    {16u,"diffusemap",false},
};
const SceneBinding m16t0p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureProjection,0u,0u,{"",0u,0x3u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,0u,{"TextureOffsetMatrix",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,1u,{"TextureOffsetMatrix",1u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,2u,{"TextureOffsetMatrix",2u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,3u,{"TextureOffsetMatrix",3u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,4u,{"TextureOffsetMatrix",4u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,5u,{"TextureOffsetMatrix",5u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,6u,{"TextureOffsetMatrix",6u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,7u,{"TextureOffsetMatrix",7u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,8u,{"TextureOffsetMatrix",8u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,9u,{"TextureOffsetMatrix",9u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,10u,{"TextureOffsetMatrix",10u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,11u,{"TextureOffsetMatrix",11u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,12u,{"TextureOffsetMatrix",12u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,13u,{"TextureOffsetMatrix",13u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,14u,{"TextureOffsetMatrix",14u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,15u,{"TextureOffsetMatrix",15u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureFactor,0u,0u,{"ffSkyColor",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material16technique0passes[] = {
    {"p0",95u,104u,m16t0p0pipeline,m16t0p0samplers,m16t0p0textures,m16t0p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material16techniques[] = {
    {"world_fixed",0,0,material16technique0passes},
};
const std::uint32_t m17p0defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p2defaults[] = {
    0x0u,
};
const std::uint32_t m17p3defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p4defaults[] = {
    0x0u,
};
const std::uint32_t m17p5defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p6defaults[] = {
    0x3f800000u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p7defaults[] = {
    0x0u,
};
const std::uint32_t m17p8defaults[] = {
    0x0u,
};
const std::uint32_t m17p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p11defaults[] = {
    0x0u,
};
const std::uint32_t m17p12defaults[] = {
    0x0u,
};
const std::uint32_t m17p13defaults[] = {
    0x0u,
};
const std::uint32_t m17p14defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m17p15sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m17p16defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m17p17defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p18defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p19defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p20defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p21defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p22defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p23defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p24defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p25defaults[] = {
    0x0u,
};
const std::uint32_t m17p26defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p27defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p28defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p29defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p30defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m17p31defaults[] = {
    0x0u,
};
const std::uint32_t m17p35defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m17p36sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::LodBias,{"",0u,0xbf800000u,ScalarKind::Float}},
};
const SamplerPropertyBinding m17p37sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::LodBias,{"",0u,0xbf800000u,ScalarKind::Float}},
};
const SamplerPropertyBinding m17p38sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::LodBias,{"",0u,0xbf800000u,ScalarKind::Float}},
};
// Supplied compiled sky.fx.o parameter27 BASEALPHAREF default at file offset0x8bc.
const std::uint32_t xboxSkyAlphaTagDefault[]={0u};
const ParameterDesc material17parameters[] = {
    {"DiffuseColour","DIFFUSECOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m17p0defaults,"",{}},
    {"SpecularColour","SPECULARCOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m17p1defaults,"",{}},
    {"SpecularPower","SPECULARPOWER",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,true,m17p2defaults,"",{}},
    {"AmbientColour","AMBIENTCOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m17p3defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m17p4defaults,"",{}},
    {"LocalLightVec","LOCALLIGHTDIRVEC",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m17p5defaults,"",{}},
    {"WorldLightVec","WORLDLIGHTDIRVEC",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m17p6defaults,"",{}},
    {"FFAmbientColor","FFAMBIENTCOLOR",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m17p7defaults,"",{}},
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m17p8defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m17p9defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m17p11defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m17p12defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m17p13defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m17p14defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m17p15sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m17p16defaults,"",{}},
    {"TextureOffset","TEXTUREOFFSET",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m17p17defaults,"",{}},
    {"TextureOffsetMatrix","TEXTUREOFFSETMATRIX",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m17p18defaults,"",{}},
    {"Fog_Br_Plus_Bm","FOG_BR_PLUS_BM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m17p19defaults,"",{}},
    {"Fog_One_Over_BrBm","FOG_ONE_OVER_BRBM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m17p20defaults,"",{}},
    {"Fog_Const_1","FOG_CONST_1",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m17p21defaults,"",{}},
    {"Fog_Const_2","FOG_CONST_2",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m17p22defaults,"",{}},
    {"Fog_Const_3","FOG_CONST_3",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m17p23defaults,"",{}},
    {"SunColor","SUNCOLOR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m17p24defaults,"",{}},
    {"FogValue","FOGVALUE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,true,m17p25defaults,"",{}},
    {"LocalWorld","LOCALWORLD",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m17p26defaults,"",{}},
    {"LocalEyePos","LOCALEYEPOS",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m17p27defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m17p28defaults,"",{}},
    {"skyrgba","SKYRGBA",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m17p29defaults,"",{}},
    {"CloudIntensity","SKY_DIFFUSESCALE",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m17p30defaults,"",{}},
    {"ffSkyBlendFactor","FFSKYBLENDFACTOR",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m17p31defaults,"",{}},
    {"SkyTextureMisc1","SKY_TEXTURE_MISC_1",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"SkyTextureMisc2","SKY_TEXTURE_MISC_2",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"SkyTextureMisc3","SKY_TEXTURE_MISC_3",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"CloudScroll","CLOUDSCROLL",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m17p35defaults,"",{}},
    {"SKY_TEXTURE_MISC_1","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"SkyTextureMisc1",m17p36sampler},
    {"SKY_TEXTURE_MISC_2","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"SkyTextureMisc2",m17p37sampler},
    {"SKY_TEXTURE_MISC_3","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"SkyTextureMisc3",m17p38sampler},
    // Xbox profile inputs have no synthesized defaults.
    {"MipMapBias","MIPMAPBIAS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"Brightness","STANDARD_BRIGHTNESS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"SkyAlphaTag","BASEALPHAREF",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,xboxSkyAlphaTagDefault,"",{}},
};
const PipelineBinding m17t0p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0x0u,ScalarKind::Integer}},
};
const PipelineBinding m17t0p1pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"",0u,0x4u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"",0u,0x5u,ScalarKind::Integer}},
};
const PipelineBinding m17t0p2pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"",0u,0x4u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"",0u,0x5u,ScalarKind::Integer}},
};
const PassDesc material17technique0passes[] = {
    {"p0",51u,52u,m17t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p1",53u,54u,m17t0p1pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p2",53u,55u,m17t0p2pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material17techniques[] = {
    {"world",1,0,material17technique0passes},
};
const std::uint32_t m18p0defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m18p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m18p2defaults[] = {
    0x0u,
};
const std::uint32_t m18p3defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m18p4defaults[] = {
    0x0u,
};
const std::uint32_t m18p5defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m18p6defaults[] = {
    0x3f800000u,
    0x0u,
    0x0u,
};
const std::uint32_t m18p7defaults[] = {
    0x0u,
};
const std::uint32_t m18p8defaults[] = {
    0x0u,
};
const std::uint32_t m18p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m18p11defaults[] = {
    0x0u,
};
const std::uint32_t m18p12defaults[] = {
    0x0u,
};
const std::uint32_t m18p13defaults[] = {
    0x0u,
};
const std::uint32_t m18p14defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m18p15sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m18p16defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m18p17defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m18p18defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m18p19defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m18p20defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m18p21defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m18p22defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m18p23defaults[] = {
    0x0u,
};
const std::uint32_t m18p24defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m18p25defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m18p26defaults[] = {
    0x0u,
};
const std::uint32_t m18p27defaults[] = {
    0x0u,
};
const std::uint32_t m18p28defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const SamplerPropertyBinding m18p30sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const std::uint32_t m18p31defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const ParameterDesc material18parameters[] = {
    {"DiffuseColour","DIFFUSECOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m18p0defaults,"",{}},
    {"SpecularColour","SPECULARCOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m18p1defaults,"",{}},
    {"SpecularPower","SPECULARPOWER",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,true,m18p2defaults,"",{}},
    {"AmbientColour","AMBIENTCOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m18p3defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m18p4defaults,"",{}},
    {"LocalLightVec","LOCALLIGHTDIRVEC",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m18p5defaults,"",{}},
    {"WorldLightVec","WORLDLIGHTDIRVEC",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m18p6defaults,"",{}},
    {"FFAmbientColor","FFAMBIENTCOLOR",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m18p7defaults,"",{}},
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m18p8defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m18p9defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m18p11defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m18p12defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m18p13defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m18p14defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m18p15sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m18p16defaults,"",{}},
    {"Fog_Br_Plus_Bm","FOG_BR_PLUS_BM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m18p17defaults,"",{}},
    {"Fog_One_Over_BrBm","FOG_ONE_OVER_BRBM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m18p18defaults,"",{}},
    {"Fog_Const_1","FOG_CONST_1",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m18p19defaults,"",{}},
    {"Fog_Const_2","FOG_CONST_2",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m18p20defaults,"",{}},
    {"Fog_Const_3","FOG_CONST_3",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m18p21defaults,"",{}},
    {"SunColor","SUNCOLOR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m18p22defaults,"",{}},
    {"FogValue","FOGVALUE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,true,m18p23defaults,"",{}},
    {"LocalWorld","LOCALWORLD",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m18p24defaults,"",{}},
    {"LocalEyePos","LOCALEYEPOS",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m18p25defaults,"",{}},
    {"ShadowMapScale","SHADOWMAPSCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m18p26defaults,"",{}},
    {"InvShadowStrength","INVSHADOWSTRENGTH",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m18p27defaults,"",{}},
    {"ShadowTransform","SHADOWTRANSFORM",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m18p28defaults,"",{}},
    {"ShadowMap","SHADOWMAP",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"shadow_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ShadowMap",m18p30sampler},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m18p31defaults,"",{}},
    // Xbox profile inputs have no synthesized defaults.
    {"Params","STANDARD_BRIGHTNESS",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"WorldView","WORLDVIEW",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,{},"",{}},
    {"Fog_DistanceScale","FOG_DISTANCE_SCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
};
const PipelineBinding m18t0p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material18technique0passes[] = {
    {"p0",56u,57u,m18t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m18t1p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const TextureBinding m18t1p0textures[] = {
    {16u,"diffusemap",false},
};
const SceneBinding m18t1p0scene[] = {
    {SceneProperty::Lighting,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material18technique1passes[] = {
    {"p0",95u,105u,m18t1p0pipeline,{},m18t1p0textures,m18t1p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material18techniques[] = {
    {"world",1,0,material18technique0passes},
    {"world_fixed",0,0,material18technique1passes},
};
const std::uint32_t m19p0defaults[] = {
    0x0u,
};
const std::uint32_t m19p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m19p3defaults[] = {
    0x0u,
};
const std::uint32_t m19p4defaults[] = {
    0x0u,
};
const std::uint32_t m19p5defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m19p6sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::LodBias,{"",0u,0xbf800000u,ScalarKind::Float}},
};
const std::uint32_t m19p7defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m19p8defaults[] = {
    0x0u,
};
const ParameterDesc material19parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m19p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m19p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m19p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m19p4defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m19p5defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m19p6sampler},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m19p7defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m19p8defaults,"",{}},
    // Source shadowmap_fx_def.h: these are dynamic inputs, with no authored defaults.
    {"ShadowAlphaEnabled","SHADOWMAP_ALPHA_ENABLED",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ShadowAlphaMin","SHADOWMAP_ALPHAMIN",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"DiffuseMapWidth","DIFFUSEMAP_WIDTH",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"DiffuseMapHeight","DIFFUSEMAP_HEIGHT",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"BaseAddressU","BASEADDRESSU",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressV","BASEADDRESSV",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"XboxDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",xboxNormalSampler},
};
const PipelineBinding m19t0p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material19technique0passes[] = {
    {"p0",58u,59u,m19t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material19techniques[] = {
    {"depth_technique_alpha",1,0,material19technique0passes},
};
const std::uint32_t m20p0defaults[] = {
    0x0u,
};
const std::uint32_t m20p1defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m20p6defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m20p7defaults[] = {
    0x3e19999au,
};
const std::uint32_t m20p8defaults[] = {
    0x3f800000u,
};
const std::uint32_t m20p9defaults[] = {
    0x0u,
};
const std::uint32_t m20p10defaults[] = {
    0x0u,
};
const std::uint32_t m20p11defaults[] = {
    0x3f800000u,
};
const std::uint32_t m20p12defaults[] = {
    0x3dcccccdu,
};
const std::uint32_t m20p13defaults[] = {
    0x3f045a1du,
    0x3f4ccccdu,
    0x3f666666u,
    0x3f800000u,
};
const std::uint32_t m20p14defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m20p15defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m20p16defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m20p17defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m20p18defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const SamplerPropertyBinding m20p19sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m20p20sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m20p21sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m20p22sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x0u,ScalarKind::Integer}},
};
const ParameterDesc material20parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m20p0defaults,"",{}},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m20p1defaults,"",{}},
    {"tex0","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"tex1","DIFFUSETEX",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"tex2","GAINMAP",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"spline","SPLINE",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BlackBloomIntensity","",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m20p6defaults,"",{}},
    {"ColourBloomIntensity","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m20p7defaults,"",{}},
    {"DetailMapIntensity","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m20p8defaults,"",{}},
    {"VisualEffectBrightness","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m20p9defaults,"",{}},
    {"VisualEffectRadialBlur","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m20p10defaults,"",{}},
    {"VisualEffectVignette","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m20p11defaults,"",{}},
    {"RadialBlurOffset","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m20p12defaults,"",{}},
    {"ColourBloomTint","",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m20p13defaults,"",{}},
    {"Desaturation","",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m20p14defaults,"",{}},
    {"Desaturation_0","",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m20p15defaults,"",{}},
    {"Desaturation_1","",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m20p16defaults,"",{}},
    {"BlackBloomIntensity_0","",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m20p17defaults,"",{}},
    {"BlackBloomIntensity_1","",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m20p18defaults,"",{}},
    {"samp0","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"tex0",m20p19sampler},
    {"samp1","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"tex1",m20p20sampler},
    {"samp2","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"tex2",m20p21sampler},
    {"spline_sample","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"spline",m20p22sampler},
};
const PipelineBinding m20t0p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"",0u,0x7u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material20technique0passes[] = {
    {"p1",60u,61u,m20t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m20t1p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"",0u,0x7u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PipelineBinding m20t1p1pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"",0u,0x7u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material20technique1passes[] = {
    {"p1",60u,62u,m20t1p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p2",60u,63u,m20t1p1pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material20techniques[] = {
    {"vt",3,0,material20technique0passes},
    {"vt",1,0,material20technique1passes},
};
const std::uint32_t m21p0defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p2defaults[] = {
    0x0u,
};
const std::uint32_t m21p3defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p4defaults[] = {
    0x0u,
};
const std::uint32_t m21p5defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p6defaults[] = {
    0x3f800000u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p7defaults[] = {
    0x0u,
};
const std::uint32_t m21p8defaults[] = {
    0x0u,
};
const std::uint32_t m21p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p11defaults[] = {
    0x0u,
};
const std::uint32_t m21p12defaults[] = {
    0x0u,
};
const std::uint32_t m21p13defaults[] = {
    0x0u,
};
const std::uint32_t m21p14defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m21p15sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m21p16defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m21p17defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p18defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p19defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p20defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p21defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p22defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p23defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p24defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p25defaults[] = {
    0x0u,
};
const std::uint32_t m21p26defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p27defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m21p28defaults[] = {
    0x0u,
};
const std::uint32_t m21p29defaults[] = {
    0x0u,
};
const std::uint32_t m21p30defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const SamplerPropertyBinding m21p32sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const std::uint32_t m21p33defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const ParameterDesc material21parameters[] = {
    {"DiffuseColour","DIFFUSECOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m21p0defaults,"",{}},
    {"SpecularColour","SPECULARCOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m21p1defaults,"",{}},
    {"SpecularPower","SPECULARPOWER",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,true,m21p2defaults,"",{}},
    {"AmbientColour","AMBIENTCOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m21p3defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m21p4defaults,"",{}},
    {"LocalLightVec","LOCALLIGHTDIRVEC",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m21p5defaults,"",{}},
    {"WorldLightVec","WORLDLIGHTDIRVEC",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m21p6defaults,"",{}},
    {"FFAmbientColor","FFAMBIENTCOLOR",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m21p7defaults,"",{}},
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m21p8defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m21p9defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m21p11defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m21p12defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m21p13defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m21p14defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m21p15sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m21p16defaults,"",{}},
    {"TextureOffset","TEXTUREOFFSET",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m21p17defaults,"",{}},
    {"TextureOffsetMatrix","TEXTUREOFFSETMATRIX",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m21p18defaults,"",{}},
    {"Fog_Br_Plus_Bm","FOG_BR_PLUS_BM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m21p19defaults,"",{}},
    {"Fog_One_Over_BrBm","FOG_ONE_OVER_BRBM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m21p20defaults,"",{}},
    {"Fog_Const_1","FOG_CONST_1",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m21p21defaults,"",{}},
    {"Fog_Const_2","FOG_CONST_2",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m21p22defaults,"",{}},
    {"Fog_Const_3","FOG_CONST_3",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m21p23defaults,"",{}},
    {"SunColor","SUNCOLOR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m21p24defaults,"",{}},
    {"FogValue","FOGVALUE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,true,m21p25defaults,"",{}},
    {"LocalWorld","LOCALWORLD",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m21p26defaults,"",{}},
    {"LocalEyePos","LOCALEYEPOS",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m21p27defaults,"",{}},
    {"ShadowMapScale","SHADOWMAPSCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m21p28defaults,"",{}},
    {"InvShadowStrength","INVSHADOWSTRENGTH",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m21p29defaults,"",{}},
    {"ShadowTransform","SHADOWTRANSFORM",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m21p30defaults,"",{}},
    {"ShadowMap","SHADOWMAP",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"shadow_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ShadowMap",m21p32sampler},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m21p33defaults,"",{}},
    // Xbox profile inputs have no synthesized defaults.
    {"ShadowMapBias","SHADOWMAP_BIAS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapScaleX","SHADOWMAP_SCALE_X",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapScaleY","SHADOWMAP_SCALE_Y",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"WorldView","WORLDVIEW",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,{},"",{}},
    {"MipMapBias","MIPMAPBIAS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"Fog_DistanceScale","FOG_DISTANCE_SCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"Brightness","STANDARD_BRIGHTNESS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapEnabled","SHADOWMAP_ENABLED",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"SurfaceReflection","SURFACE_REFLECTION",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"RainIntensity","RAIN_INTENSITY",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"IsParallexMapped","IS_PARALLEX_MAPPED",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"Lights","AUXILIARY_LIGHTS",ParameterKind::Matrix,ScalarKind::Float,4u,4u,6u,false,{},"",{}},
    {"ActiveAuxiliaryLight0","ACTIVE_AUXILIARY_LIGHT0",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ActiveAuxiliaryLight1","ACTIVE_AUXILIARY_LIGHT1",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ActiveAuxiliaryLight2","ACTIVE_AUXILIARY_LIGHT2",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ActiveAuxiliaryLight3","ACTIVE_AUXILIARY_LIGHT3",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ActiveAuxiliaryLight4","ACTIVE_AUXILIARY_LIGHT4",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ActiveAuxiliaryLight5","ACTIVE_AUXILIARY_LIGHT5",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"XboxShadowSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ShadowMap",xboxDepthSampler},
    {"BaseAddressU","BASEADDRESSU",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressV","BASEADDRESSV",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"XboxDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",xboxNormalSampler},
};
const PipelineBinding m21t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material21technique0passes[] = {
    {"p0",64u,65u,m21t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m21t1p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material21technique1passes[] = {
    {"p0",66u,67u,m21t1p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m21t2p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const SceneBinding m21t2p0scene[] = {
    {SceneProperty::TextureProjection,3u,0u,{"",0u,0x2u,ScalarKind::Integer}},
};
const PassDesc material21technique2passes[] = {
    {"p0",66u,68u,m21t2p0pipeline,{},{},m21t2p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m21t3p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const SceneBinding m21t3p0scene[] = {
    {SceneProperty::TextureProjection,3u,0u,{"",0u,0x2u,ScalarKind::Integer}},
};
const PassDesc material21technique3passes[] = {
    {"p0",66u,69u,m21t3p0pipeline,{},{},m21t3p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m21t4p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const SceneBinding m21t4p0scene[] = {
    {SceneProperty::TextureProjection,3u,0u,{"",0u,0x2u,ScalarKind::Integer}},
};
const PassDesc material21technique4passes[] = {
    {"p0",66u,70u,m21t4p0pipeline,{},{},m21t4p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m21t5p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const SceneBinding m21t5p0scene[] = {
    {SceneProperty::TextureProjection,3u,0u,{"",0u,0x2u,ScalarKind::Integer}},
};
const PassDesc material21technique5passes[] = {
    {"p0",66u,71u,m21t5p0pipeline,{},{},m21t5p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m21t6p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const SceneBinding m21t6p0scene[] = {
    {SceneProperty::TextureProjection,3u,0u,{"",0u,0x2u,ScalarKind::Integer}},
};
const PassDesc material21technique6passes[] = {
    {"p0",66u,71u,m21t6p0pipeline,{},{},m21t6p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m21t7p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m21t7p0samplers[] = {
    {16u,gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const TextureBinding m21t7p0textures[] = {
    {16u,"diffusemap",false},
};
const SceneBinding m21t7p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureProjection,0u,0u,{"",0u,0x3u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,0u,{"TextureOffsetMatrix",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,1u,{"TextureOffsetMatrix",1u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,2u,{"TextureOffsetMatrix",2u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,3u,{"TextureOffsetMatrix",3u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,4u,{"TextureOffsetMatrix",4u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,5u,{"TextureOffsetMatrix",5u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,6u,{"TextureOffsetMatrix",6u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,7u,{"TextureOffsetMatrix",7u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,8u,{"TextureOffsetMatrix",8u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,9u,{"TextureOffsetMatrix",9u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,10u,{"TextureOffsetMatrix",10u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,11u,{"TextureOffsetMatrix",11u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,12u,{"TextureOffsetMatrix",12u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,13u,{"TextureOffsetMatrix",13u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,14u,{"TextureOffsetMatrix",14u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,15u,{"TextureOffsetMatrix",15u,0x0u,ScalarKind::Float}},
    {SceneProperty::Lighting,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::VertexColour,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::SpecularEnabled,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::AmbientColour,0u,0u,{"FFAmbientColor",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::MaterialDiffuse,0u,0u,{"",0u,0x3f800000u,ScalarKind::Float}},
    {SceneProperty::MaterialDiffuse,0u,1u,{"",0u,0x3f800000u,ScalarKind::Float}},
    {SceneProperty::MaterialDiffuse,0u,2u,{"",0u,0x3f800000u,ScalarKind::Float}},
    {SceneProperty::MaterialDiffuse,0u,3u,{"",0u,0x3f800000u,ScalarKind::Float}},
    {SceneProperty::LightType,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::LightEnabled,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::LightEnabled,1u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::LightEnabled,2u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::LightAmbient,0u,0u,{"",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightAmbient,0u,1u,{"",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightAmbient,0u,2u,{"",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightAmbient,0u,3u,{"",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDiffuse,0u,0u,{"DiffuseColour",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDiffuse,0u,1u,{"DiffuseColour",1u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDiffuse,0u,2u,{"DiffuseColour",2u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDiffuse,0u,3u,{"DiffuseColour",3u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDirection,0u,0u,{"WorldLightVec",0u,0x3f800000u,ScalarKind::Float}},
    {SceneProperty::LightDirection,0u,1u,{"WorldLightVec",1u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDirection,0u,2u,{"WorldLightVec",2u,0x0u,ScalarKind::Float}},
};
const PassDesc material21technique7passes[] = {
    {"p0",95u,106u,m21t7p0pipeline,m21t7p0samplers,m21t7p0textures,m21t7p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material21techniques[] = {
    {"world",1,0,material21technique0passes},
    {"world",3,1,material21technique1passes},
    {"world",3,2,material21technique2passes},
    {"world",3,3,material21technique3passes},
    {"world",3,4,material21technique4passes},
    {"world",3,5,material21technique5passes},
    {"world",3,6,material21technique6passes},
    {"world_fixed",0,0,material21technique7passes},
};
const std::uint32_t m22p0defaults[] = {
    0x0u,
};
const std::uint32_t m22p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m22p3defaults[] = {
    0x0u,
};
const std::uint32_t m22p4defaults[] = {
    0x0u,
};
const std::uint32_t m22p5defaults[] = {
    0x0u,
};
const std::uint32_t m22p6defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m22p7sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m22p8defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m22p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m22p10defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m22p11defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m22p12defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m22p13defaults[] = {
    0x0u,
};
const std::uint32_t m22p14defaults[] = {
    0x0u,
};
const std::uint32_t m22p15defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m22p16defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m22p17defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m22p18defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m22p19defaults[] = {
    0x0u,
};
const std::uint32_t m22p20defaults[] = {
    0x0u,
};
const std::uint32_t m22p21defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m22p22defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m22p23defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m22p24defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m22p26defaults[] = {
    0x0u,
};
const std::uint32_t m22p27defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t xboxBoneSpecMapScaleDefault[]={0x40400000u};
const ParameterDesc material22parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m22p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m22p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m22p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m22p4defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m22p5defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m22p6defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m22p7sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m22p8defaults,"",{}},
    {"LocalEyePos","LOCALEYEPOS",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m22p9defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m22p10defaults,"",{}},
    {"BlendMatrices","BLENDMATRICES",ParameterKind::Matrix,ScalarKind::Float,4u,4u,16u,false,m22p11defaults,"",{}},
    {"WorldView","WORLDVIEW",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m22p12defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m22p13defaults,"",{}},
    {"AmbientCoeff","AMBIENTCOEFF",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m22p14defaults,"",{}},
    {"DiffuseMin","DIFFUSEMIN",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m22p15defaults,"",{}},
    {"DiffuseRange","DIFFUSERANGE",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m22p16defaults,"",{}},
    {"SpecularMin","SPECULARMIN",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m22p17defaults,"",{}},
    {"SpecularRange","SPECULARRANGE",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m22p18defaults,"",{}},
    {"SpecularPower","SPECULARPOWER",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m22p19defaults,"",{}},
    {"EnvmapPower","ENVMAPPOWER",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m22p20defaults,"",{}},
    {"EnvmapMin","ENVMAPMIN",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m22p21defaults,"",{}},
    {"EnvmapRange","ENVMAPANGE",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m22p22defaults,"",{}},
    {"LocalColourMatrix","LOCALCOLOURMATRIX",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m22p23defaults,"",{}},
    {"LocalDirectionMatrix","LOCALDIRECTIONMATRIX",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m22p24defaults,"",{}},
    {"ShadowMap","SHADOWMAP",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"ShadowMapScale","SHADOWMAPSCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m22p26defaults,"",{}},
    {"ShadowTransform","SHADOWTRANSFORM",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m22p27defaults,"",{}},
    {"Brightness","STANDARD_BRIGHTNESS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"SpecMapScale","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,xboxBoneSpecMapScaleDefault,"",{}},
    {"BaseAddressU","BASEADDRESSU",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressV","BASEADDRESSV",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"XboxDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",xboxNormalSampler},
    {"XboxBoneEnvironmentSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"EnvMapTexture",xboxNormalSampler},
    {"XboxSpecularSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"SpecularMap",xboxNormalSampler},
    {"EnvMapTexture","EnvMapTexture",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"SpecularMap","SPECULARMAPTEXTURE",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
};
const PipelineBinding m22t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0x7u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const SceneBinding m22t0p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,1u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,2u,0u,{"",0u,0x2u,ScalarKind::Integer}},
};
const PassDesc material22technique0passes[] = {
    {"p0",72u,73u,m22t0p0pipeline,{},{},m22t0p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material22techniques[] = {
    {"world",1,0,material22technique0passes},
};
const std::uint32_t m23p0defaults[] = {
    0x0u,
};
const std::uint32_t m23p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m23p3defaults[] = {
    0x0u,
};
const std::uint32_t m23p4defaults[] = {
    0x0u,
};
const std::uint32_t m23p5defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m23p6sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::LodBias,{"",0u,0xbf800000u,ScalarKind::Float}},
};
const std::uint32_t m23p7defaults[] = {
    0x0u,
};
const std::uint32_t m23p8defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const ParameterDesc material23parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m23p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m23p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m23p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m23p4defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m23p5defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m23p6sampler},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m23p7defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m23p8defaults,"",{}},
    // Source shadowmap_fx_def.h: these are dynamic inputs, with no authored defaults.
    {"ShadowAlphaEnabled","SHADOWMAP_ALPHA_ENABLED",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ShadowAlphaMin","SHADOWMAP_ALPHAMIN",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"DiffuseMapWidth","DIFFUSEMAP_WIDTH",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"DiffuseMapHeight","DIFFUSEMAP_HEIGHT",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"BaseAddressU","BASEADDRESSU",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressV","BASEADDRESSV",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"XboxDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",xboxNormalSampler},
};
const PipelineBinding m23t0p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material23technique0passes[] = {
    {"p0",58u,59u,m23t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material23techniques[] = {
    {"depth_technique_alpha",1,0,material23technique0passes},
};
const PipelineBinding m24t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthTest,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0x8u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0x0u,ScalarKind::Integer}},
};
const SceneBinding m24t0p0scene[] = {
    {SceneProperty::Lighting,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::VertexColour,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
};
const PassDesc material24technique0passes[] = {
    {"p0",95u,107u,m24t0p0pipeline,{},{},m24t0p0scene,true,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material24techniques[] = {
    {"world_min",0,0,material24technique0passes},
};
const std::uint32_t m25p0defaults[] = {
    0x0u,
};
const std::uint32_t m25p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m25p3defaults[] = {
    0x0u,
};
const std::uint32_t m25p4defaults[] = {
    0x0u,
};
const std::uint32_t m25p5defaults[] = {
    0x0u,
};
const std::uint32_t m25p6defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m25p7sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m25p8defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m25p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m25p10defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m25p11defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m25p12defaults[] = {
    0x0u,
};
const ParameterDesc material25parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m25p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m25p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m25p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m25p4defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m25p5defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m25p6defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m25p7sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m25p8defaults,"",{}},
    {"TextureOffset","TEXTUREOFFSET",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m25p9defaults,"",{}},
    {"TextureOffsetMatrix","TEXTUREOFFSETMATRIX",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m25p10defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m25p11defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m25p12defaults,"",{}},
};
const PipelineBinding m25t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const SceneBinding m25t0p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,1u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::TextureCoordinate,2u,0u,{"",0u,0x2u,ScalarKind::Integer}},
};
const PassDesc material25technique0passes[] = {
    {"p0",47u,74u,m25t0p0pipeline,{},{},m25t0p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m25t1p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m25t1p0samplers[] = {
    {16u,gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const TextureBinding m25t1p0textures[] = {
    {16u,"diffusemap",false},
};
const SceneBinding m25t1p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureProjection,0u,0u,{"",0u,0x3u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,0u,{"TextureOffsetMatrix",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,1u,{"TextureOffsetMatrix",1u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,2u,{"TextureOffsetMatrix",2u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,3u,{"TextureOffsetMatrix",3u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,4u,{"TextureOffsetMatrix",4u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,5u,{"TextureOffsetMatrix",5u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,6u,{"TextureOffsetMatrix",6u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,7u,{"TextureOffsetMatrix",7u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,8u,{"TextureOffsetMatrix",8u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,9u,{"TextureOffsetMatrix",9u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,10u,{"TextureOffsetMatrix",10u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,11u,{"TextureOffsetMatrix",11u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,12u,{"TextureOffsetMatrix",12u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,13u,{"TextureOffsetMatrix",13u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,14u,{"TextureOffsetMatrix",14u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,15u,{"TextureOffsetMatrix",15u,0x0u,ScalarKind::Float}},
    {SceneProperty::Lighting,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material25technique1passes[] = {
    {"p0",95u,108u,m25t1p0pipeline,m25t1p0samplers,m25t1p0textures,m25t1p0scene,true,SurfaceVertexLayout::PositionNormalColourUv2},
};
const TechniqueDesc material25techniques[] = {
    {"world",1,0,material25technique0passes},
    {"world_fixed",0,0,material25technique1passes},
};
const std::uint32_t m26p0defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p2defaults[] = {
    0x0u,
};
const std::uint32_t m26p3defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p4defaults[] = {
    0x0u,
};
const std::uint32_t m26p5defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p6defaults[] = {
    0x3f800000u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p7defaults[] = {
    0x0u,
};
const std::uint32_t m26p8defaults[] = {
    0x0u,
};
const std::uint32_t m26p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p11defaults[] = {
    0x0u,
};
const std::uint32_t m26p12defaults[] = {
    0x0u,
};
const std::uint32_t m26p13defaults[] = {
    0x0u,
};
const std::uint32_t m26p14defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m26p15sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m26p16defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m26p17defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p18defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p19defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p20defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p21defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p22defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p23defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p24defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p25defaults[] = {
    0x0u,
};
const std::uint32_t m26p26defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p27defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m26p28defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const SamplerPropertyBinding m26p32sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m26p33sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m26p34defaults[] = {
    0x0u,
};
const std::uint32_t m26p35defaults[] = {
    0x0u,
};
const std::uint32_t m26p36defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const SamplerPropertyBinding m26p38sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const ParameterDesc material26parameters[] = {
    {"DiffuseColour","DIFFUSECOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m26p0defaults,"",{}},
    {"SpecularColour","SPECULARCOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m26p1defaults,"",{}},
    {"SpecularPower","SPECULARPOWER",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,true,m26p2defaults,"",{}},
    {"AmbientColour","AMBIENTCOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m26p3defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m26p4defaults,"",{}},
    {"LocalLightVec","LOCALLIGHTDIRVEC",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m26p5defaults,"",{}},
    {"WorldLightVec","WORLDLIGHTDIRVEC",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m26p6defaults,"",{}},
    {"FFAmbientColor","FFAMBIENTCOLOR",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m26p7defaults,"",{}},
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m26p8defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m26p9defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m26p11defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m26p12defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m26p13defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m26p14defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m26p15sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m26p16defaults,"",{}},
    {"TextureOffset","TEXTUREOFFSET",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m26p17defaults,"",{}},
    {"TextureOffsetMatrix","TEXTUREOFFSETMATRIX",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m26p18defaults,"",{}},
    {"Fog_Br_Plus_Bm","FOG_BR_PLUS_BM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m26p19defaults,"",{}},
    {"Fog_One_Over_BrBm","FOG_ONE_OVER_BRBM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m26p20defaults,"",{}},
    {"Fog_Const_1","FOG_CONST_1",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m26p21defaults,"",{}},
    {"Fog_Const_2","FOG_CONST_2",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m26p22defaults,"",{}},
    {"Fog_Const_3","FOG_CONST_3",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m26p23defaults,"",{}},
    {"SunColor","SUNCOLOR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m26p24defaults,"",{}},
    {"FogValue","FOGVALUE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,true,m26p25defaults,"",{}},
    {"LocalWorld","LOCALWORLD",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m26p26defaults,"",{}},
    {"LocalEyePos","LOCALEYEPOS",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m26p27defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m26p28defaults,"",{}},
    {"normalmap","NormalMapTexture",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"specularmap","SPECULARMAPTEXTURE",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"heightmap","HeightMapTexture",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"normal_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"normalmap",m26p32sampler},
    {"specular_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"specularmap",m26p33sampler},
    {"ShadowMapScale","SHADOWMAPSCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m26p34defaults,"",{}},
    {"InvShadowStrength","INVSHADOWSTRENGTH",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m26p35defaults,"",{}},
    {"ShadowTransform","SHADOWTRANSFORM",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m26p36defaults,"",{}},
    {"ShadowMap","SHADOWMAP",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"shadow_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ShadowMap",m26p38sampler},
    {"WorldView","WORLDVIEW",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,{},"",{}},
    {"MipMapBias","MIPMAPBIAS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"Fog_DistanceScale","FOG_DISTANCE_SCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"Brightness","STANDARD_BRIGHTNESS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapBias","SHADOWMAP_BIAS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapScaleX","SHADOWMAP_SCALE_X",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapScaleY","SHADOWMAP_SCALE_Y",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapEnabled","SHADOWMAP_ENABLED",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"SurfaceReflection","SURFACE_REFLECTION",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"RainIntensity","RAIN_INTENSITY",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"IsParallexMapped","IS_PARALLEX_MAPPED",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"Lights","AUXILIARY_LIGHTS",ParameterKind::Matrix,ScalarKind::Float,4u,4u,6u,false,{},"",{}},
    {"ActiveAuxiliaryLight0","ACTIVE_AUXILIARY_LIGHT0",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ActiveAuxiliaryLight1","ACTIVE_AUXILIARY_LIGHT1",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ActiveAuxiliaryLight2","ACTIVE_AUXILIARY_LIGHT2",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ActiveAuxiliaryLight3","ACTIVE_AUXILIARY_LIGHT3",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ActiveAuxiliaryLight4","ACTIVE_AUXILIARY_LIGHT4",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ActiveAuxiliaryLight5","ACTIVE_AUXILIARY_LIGHT5",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"XboxShadowSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ShadowMap",xboxDepthSampler},
    {"BaseAddressU","BASEADDRESSU",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressV","BASEADDRESSV",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"XboxDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",xboxNormalSampler},
    {"XboxNormalSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"normalmap",xboxNormalSampler},
    {"XboxSpecularSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"specularmap",xboxNormalSampler},
};
const PipelineBinding m26t0p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material26technique0passes[] = {
    {"p0",75u,76u,m26t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m26t1p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material26technique1passes[] = {
    {"p0",77u,78u,m26t1p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m26t2p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material26technique2passes[] = {
    {"p0",77u,79u,m26t2p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m26t3p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material26technique3passes[] = {
    {"p0",77u,80u,m26t3p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m26t4p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material26technique4passes[] = {
    {"p0",77u,81u,m26t4p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m26t5p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material26technique5passes[] = {
    {"p0",77u,82u,m26t5p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m26t6p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material26technique6passes[] = {
    {"p0",83u,84u,m26t6p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m26t7p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m26t7p0samplers[] = {
    {16u,gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const TextureBinding m26t7p0textures[] = {
    {16u,"diffusemap",false},
};
const SceneBinding m26t7p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureProjection,0u,0u,{"",0u,0x3u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,0u,{"TextureOffsetMatrix",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,1u,{"TextureOffsetMatrix",1u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,2u,{"TextureOffsetMatrix",2u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,3u,{"TextureOffsetMatrix",3u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,4u,{"TextureOffsetMatrix",4u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,5u,{"TextureOffsetMatrix",5u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,6u,{"TextureOffsetMatrix",6u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,7u,{"TextureOffsetMatrix",7u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,8u,{"TextureOffsetMatrix",8u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,9u,{"TextureOffsetMatrix",9u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,10u,{"TextureOffsetMatrix",10u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,11u,{"TextureOffsetMatrix",11u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,12u,{"TextureOffsetMatrix",12u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,13u,{"TextureOffsetMatrix",13u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,14u,{"TextureOffsetMatrix",14u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,15u,{"TextureOffsetMatrix",15u,0x0u,ScalarKind::Float}},
    {SceneProperty::Lighting,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::VertexColour,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::SpecularEnabled,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::AmbientColour,0u,0u,{"FFAmbientColor",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::MaterialDiffuse,0u,0u,{"",0u,0x3f800000u,ScalarKind::Float}},
    {SceneProperty::MaterialDiffuse,0u,1u,{"",0u,0x3f800000u,ScalarKind::Float}},
    {SceneProperty::MaterialDiffuse,0u,2u,{"",0u,0x3f800000u,ScalarKind::Float}},
    {SceneProperty::MaterialDiffuse,0u,3u,{"",0u,0x3f800000u,ScalarKind::Float}},
    {SceneProperty::LightType,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::LightEnabled,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::LightEnabled,1u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::LightEnabled,2u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::LightAmbient,0u,0u,{"",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightAmbient,0u,1u,{"",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightAmbient,0u,2u,{"",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightAmbient,0u,3u,{"",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDiffuse,0u,0u,{"DiffuseColour",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDiffuse,0u,1u,{"DiffuseColour",1u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDiffuse,0u,2u,{"DiffuseColour",2u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDiffuse,0u,3u,{"DiffuseColour",3u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDirection,0u,0u,{"WorldLightVec",0u,0x3f800000u,ScalarKind::Float}},
    {SceneProperty::LightDirection,0u,1u,{"WorldLightVec",1u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDirection,0u,2u,{"WorldLightVec",2u,0x0u,ScalarKind::Float}},
};
const PassDesc material26technique7passes[] = {
    {"p0",95u,109u,m26t7p0pipeline,m26t7p0samplers,m26t7p0textures,m26t7p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material26techniques[] = {
    {"worldnormalmap_2_0",3,0,material26technique0passes},
    {"worldnormalmap_2_0",3,1,material26technique1passes},
    {"worldnormalmap_2_0",3,2,material26technique2passes},
    {"worldnormalmap_2_0",3,3,material26technique3passes},
    {"worldnormalmap_2_0",3,4,material26technique4passes},
    {"worldnormalmap_2_0",3,5,material26technique5passes},
    {"worldnormalmap_1_1",1,0,material26technique6passes},
    {"world_fixed",0,0,material26technique7passes},
};
const std::uint32_t m27p0defaults[] = {
    0x0u,
};
const std::uint32_t m27p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m27p3defaults[] = {
    0x0u,
};
const std::uint32_t m27p4defaults[] = {
    0x0u,
};
const std::uint32_t m27p5defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m27p6sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::LodBias,{"",0u,0xbf800000u,ScalarKind::Float}},
};
const std::uint32_t m27p7defaults[] = {
    0x0u,
};
const std::uint32_t m27p8defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const ParameterDesc material27parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m27p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m27p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m27p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m27p4defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m27p5defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m27p6sampler},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m27p7defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m27p8defaults,"",{}},
};
const PipelineBinding m27t0p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material27technique0passes[] = {
    {"p0",10u,32u,m27t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material27techniques[] = {
    {"depth_technique_noalpha",1,0,material27technique0passes},
};
const std::uint32_t m28p0defaults[] = {
    0x0u,
};
const std::uint32_t m28p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m28p3defaults[] = {
    0x0u,
};
const std::uint32_t m28p4defaults[] = {
    0x0u,
};
const std::uint32_t m28p5defaults[] = {
    0x0u,
};
const std::uint32_t m28p6defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m28p7sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m28p8defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m28p9defaults[] = {
    0x0u,
};
const ParameterDesc material28parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m28p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m28p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m28p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m28p4defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m28p5defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m28p6defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m28p7sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m28p8defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m28p9defaults,"",{}},
};
const PipelineBinding m28t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m28t0p0samplers[] = {
    {16u,gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const TextureBinding m28t0p0textures[] = {
    {16u,"diffusemap",false},
};
const SceneBinding m28t0p0scene[] = {
    {SceneProperty::Lighting,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material28technique0passes[] = {
    {"p0",95u,110u,m28t0p0pipeline,m28t0p0samplers,m28t0p0textures,m28t0p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material28techniques[] = {
    {"world_fixed",0,0,material28technique0passes},
};
const std::uint32_t m29p0defaults[] = {
    0x0u,
};
const std::uint32_t m29p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m29p3defaults[] = {
    0x0u,
};
const std::uint32_t m29p4defaults[] = {
    0x0u,
};
const std::uint32_t m29p5defaults[] = {
    0x0u,
};
const std::uint32_t m29p6defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m29p7sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m29p8defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m29p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const ParameterDesc material29parameters[] = {
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m29p0defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m29p1defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m29p3defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m29p4defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m29p5defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m29p6defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m29p7sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m29p8defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m29p9defaults,"",{}},
};
const PipelineBinding m29t0p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0x7u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material29technique0passes[] = {
    {"p0",47u,35u,m29t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m29t1p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"",0u,0x7u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m29t1p0samplers[] = {
    {16u,gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const TextureBinding m29t1p0textures[] = {
    {16u,"diffusemap",false},
};
const SceneBinding m29t1p0scene[] = {
    {SceneProperty::Lighting,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material29technique1passes[] = {
    {"p0",95u,111u,m29t1p0pipeline,m29t1p0samplers,m29t1p0textures,m29t1p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material29techniques[] = {
    {"world",1,0,material29technique0passes},
    {"world_fixed",0,0,material29technique1passes},
};
const std::uint32_t m30p0defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p1defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p2defaults[] = {
    0x0u,
};
const std::uint32_t m30p3defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p4defaults[] = {
    0x0u,
};
const std::uint32_t m30p5defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p6defaults[] = {
    0x3f800000u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p7defaults[] = {
    0x0u,
};
const std::uint32_t m30p8defaults[] = {
    0x0u,
};
const std::uint32_t m30p9defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p11defaults[] = {
    0x0u,
};
const std::uint32_t m30p12defaults[] = {
    0x0u,
};
const std::uint32_t m30p13defaults[] = {
    0x0u,
};
const std::uint32_t m30p14defaults[] = {
    0x0u,
};
const SamplerPropertyBinding m30p15sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m30p16defaults[] = {
    0x3f1ccccdu,
    0x3f03f141u,
    0x3d93a92au,
};
const std::uint32_t m30p17defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p18defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p19defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p20defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p21defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p22defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p23defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p24defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p25defaults[] = {
    0x0u,
};
const std::uint32_t m30p26defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p27defaults[] = {
    0x0u,
    0x0u,
    0x0u,
};
const std::uint32_t m30p28defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const SamplerPropertyBinding m30p33sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m30p34sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const SamplerPropertyBinding m30p35sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::Anisotropy,{"BaseTextureFilterParam",0u,0x0u,ScalarKind::Integer}},
};
const std::uint32_t m30p36defaults[] = {
    0x0u,
};
const std::uint32_t m30p37defaults[] = {
    0x0u,
};
const std::uint32_t m30p38defaults[] = {
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
    0x0u,
};
const SamplerPropertyBinding m30p40sampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0x2u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const std::uint32_t m30p41defaults[] = {
    0x41000000u,
};
// worldreflect.fx.o parameter21 SURFACE_REFLECTION file0x700: authored float zero.
// Supplied worldreflect.fx.o: non-shared param21/22 file0x700/0x750.
// Runtime updates use absolute global handles at ASI0x10035f7b/0x10035fcc.
const std::uint32_t xboxSurfaceReflectionDefault[]={0u};
const std::uint32_t xboxRainIntensityDefault[]={0u};
const ParameterDesc material30parameters[] = {
    {"DiffuseColour","DIFFUSECOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m30p0defaults,"",{}},
    {"SpecularColour","SPECULARCOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m30p1defaults,"",{}},
    {"SpecularPower","SPECULARPOWER",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,true,m30p2defaults,"",{}},
    {"AmbientColour","AMBIENTCOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m30p3defaults,"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m30p4defaults,"",{}},
    {"LocalLightVec","LOCALLIGHTDIRVEC",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m30p5defaults,"",{}},
    {"WorldLightVec","WORLDLIGHTDIRVEC",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m30p6defaults,"",{}},
    {"FFAmbientColor","FFAMBIENTCOLOR",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m30p7defaults,"",{}},
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,m30p8defaults,"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,true,m30p9defaults,"",{}},
    {"diffusemap","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m30p11defaults,"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m30p12defaults,"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m30p13defaults,"",{}},
    {"BaseTextureFilterParam","BASETEXTUREFILTERPARAM",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,m30p14defaults,"",{}},
    {"diffuse_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",m30p15sampler},
    {"LUMINANCE_VECTOR","",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m30p16defaults,"",{}},
    {"TextureOffset","TEXTUREOFFSET",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,m30p17defaults,"",{}},
    {"TextureOffsetMatrix","TEXTUREOFFSETMATRIX",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m30p18defaults,"",{}},
    {"Fog_Br_Plus_Bm","FOG_BR_PLUS_BM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m30p19defaults,"",{}},
    {"Fog_One_Over_BrBm","FOG_ONE_OVER_BRBM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m30p20defaults,"",{}},
    {"Fog_Const_1","FOG_CONST_1",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m30p21defaults,"",{}},
    {"Fog_Const_2","FOG_CONST_2",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,true,m30p22defaults,"",{}},
    {"Fog_Const_3","FOG_CONST_3",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m30p23defaults,"",{}},
    {"SunColor","SUNCOLOR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,true,m30p24defaults,"",{}},
    {"FogValue","FOGVALUE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,true,m30p25defaults,"",{}},
    {"LocalWorld","LOCALWORLD",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m30p26defaults,"",{}},
    {"LocalEyePos","LOCALEYEPOS",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,m30p27defaults,"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m30p28defaults,"",{}},
    {"normalmap","NormalMapTexture",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,true,{},"",{}},
    {"specularmap","SPECULARMAPTEXTURE",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,true,{},"",{}},
    {"heightmap","HeightMapTexture",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,true,{},"",{}},
    {"ReflectedTex","REFLECTEDTEX",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"normal_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"normalmap",m30p33sampler},
    {"specular_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"specularmap",m30p34sampler},
    {"reflected_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ReflectedTex",m30p35sampler},
    {"ShadowMapScale","SHADOWMAPSCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m30p36defaults,"",{}},
    {"InvShadowStrength","INVSHADOWSTRENGTH",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m30p37defaults,"",{}},
    {"ShadowTransform","SHADOWTRANSFORM",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,m30p38defaults,"",{}},
    {"ShadowMap","SHADOWMAP",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"shadow_sampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ShadowMap",m30p40sampler},
    {"SpecScale","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,m30p41defaults,"",{}},
    {"WorldView","WORLDVIEW",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,{},"",{}},
    {"MipMapBias","MIPMAPBIAS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"Fog_DistanceScale","FOG_DISTANCE_SCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"Brightness","STANDARD_BRIGHTNESS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapBias","SHADOWMAP_BIAS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapScaleX","SHADOWMAP_SCALE_X",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapScaleY","SHADOWMAP_SCALE_Y",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapEnabled","SHADOWMAP_ENABLED",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"SurfaceReflection","SURFACE_REFLECTION",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,xboxSurfaceReflectionDefault,"",{}},
    {"RainIntensity","RAIN_INTENSITY",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,xboxRainIntensityDefault,"",{}},
    {"IsParallexMapped","IS_PARALLEX_MAPPED",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"Lights","AUXILIARY_LIGHTS",ParameterKind::Matrix,ScalarKind::Float,4u,4u,6u,false,{},"",{}},
    {"ActiveAuxiliaryLight0","ACTIVE_AUXILIARY_LIGHT0",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ActiveAuxiliaryLight1","ACTIVE_AUXILIARY_LIGHT1",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ActiveAuxiliaryLight2","ACTIVE_AUXILIARY_LIGHT2",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ActiveAuxiliaryLight3","ACTIVE_AUXILIARY_LIGHT3",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ActiveAuxiliaryLight4","ACTIVE_AUXILIARY_LIGHT4",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ActiveAuxiliaryLight5","ACTIVE_AUXILIARY_LIGHT5",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"RainSplashTexture","RAINSPLASHTEX",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"XboxShadowSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"ShadowMap",xboxDepthSampler},
    {"XboxRainSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"RainSplashTexture",xboxRainSampler},
    {"BaseAddressU","BASEADDRESSU",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressV","BASEADDRESSV",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"XboxDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",xboxNormalSampler},
    {"XboxNormalSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"normalmap",xboxNormalSampler},
    {"XboxSpecularSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"specularmap",xboxNormalSampler},
};
const PipelineBinding m30t0p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material30technique0passes[] = {
    {"p0",85u,86u,m30t0p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m30t1p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material30technique1passes[] = {
    {"p0",87u,88u,m30t1p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m30t2p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material30technique2passes[] = {
    {"p0",87u,89u,m30t2p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m30t3p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material30technique3passes[] = {
    {"p0",87u,90u,m30t3p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m30t4p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material30technique4passes[] = {
    {"p0",87u,91u,m30t4p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m30t5p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const PassDesc material30technique5passes[] = {
    {"p0",87u,92u,m30t5p0pipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m30t6p0pipeline[] = {
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const SceneBinding m30t6p0scene[] = {
    {SceneProperty::TextureProjection,1u,0u,{"",0u,0x2u,ScalarKind::Integer}},
};
const PassDesc material30technique6passes[] = {
    {"p0",93u,94u,m30t6p0pipeline,{},{},m30t6p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding m30t7p0pipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthCompare,{"",0u,0x3u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0x0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0x0u,ScalarKind::Integer}},
};
const SamplerBinding m30t7p0samplers[] = {
    {16u,gpu::SamplerProperty::AddressU,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::AddressV,{"",0u,0x0u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MipFilter,{"",0u,0x2u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MinFilter,{"",0u,0x1u,ScalarKind::Integer}},
    {16u,gpu::SamplerProperty::MagFilter,{"",0u,0x1u,ScalarKind::Integer}},
};
const TextureBinding m30t7p0textures[] = {
    {16u,"diffusemap",false},
};
const SceneBinding m30t7p0scene[] = {
    {SceneProperty::TextureCoordinate,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::TextureProjection,0u,0u,{"",0u,0x3u,ScalarKind::Integer}},
    {SceneProperty::TextureTransform,0u,0u,{"TextureOffsetMatrix",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,1u,{"TextureOffsetMatrix",1u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,2u,{"TextureOffsetMatrix",2u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,3u,{"TextureOffsetMatrix",3u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,4u,{"TextureOffsetMatrix",4u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,5u,{"TextureOffsetMatrix",5u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,6u,{"TextureOffsetMatrix",6u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,7u,{"TextureOffsetMatrix",7u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,8u,{"TextureOffsetMatrix",8u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,9u,{"TextureOffsetMatrix",9u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,10u,{"TextureOffsetMatrix",10u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,11u,{"TextureOffsetMatrix",11u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,12u,{"TextureOffsetMatrix",12u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,13u,{"TextureOffsetMatrix",13u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,14u,{"TextureOffsetMatrix",14u,0x0u,ScalarKind::Float}},
    {SceneProperty::TextureTransform,0u,15u,{"TextureOffsetMatrix",15u,0x0u,ScalarKind::Float}},
    {SceneProperty::Lighting,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::VertexColour,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::SpecularEnabled,0u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::AmbientColour,0u,0u,{"FFAmbientColor",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::MaterialDiffuse,0u,0u,{"",0u,0x3f800000u,ScalarKind::Float}},
    {SceneProperty::MaterialDiffuse,0u,1u,{"",0u,0x3f800000u,ScalarKind::Float}},
    {SceneProperty::MaterialDiffuse,0u,2u,{"",0u,0x3f800000u,ScalarKind::Float}},
    {SceneProperty::MaterialDiffuse,0u,3u,{"",0u,0x3f800000u,ScalarKind::Float}},
    {SceneProperty::LightType,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::LightEnabled,0u,0u,{"",0u,0x1u,ScalarKind::Integer}},
    {SceneProperty::LightEnabled,1u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::LightEnabled,2u,0u,{"",0u,0x0u,ScalarKind::Integer}},
    {SceneProperty::LightAmbient,0u,0u,{"",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightAmbient,0u,1u,{"",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightAmbient,0u,2u,{"",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightAmbient,0u,3u,{"",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDiffuse,0u,0u,{"DiffuseColour",0u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDiffuse,0u,1u,{"DiffuseColour",1u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDiffuse,0u,2u,{"DiffuseColour",2u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDiffuse,0u,3u,{"DiffuseColour",3u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDirection,0u,0u,{"WorldLightVec",0u,0x3f800000u,ScalarKind::Float}},
    {SceneProperty::LightDirection,0u,1u,{"WorldLightVec",1u,0x0u,ScalarKind::Float}},
    {SceneProperty::LightDirection,0u,2u,{"WorldLightVec",2u,0x0u,ScalarKind::Float}},
};
const PassDesc material30technique7passes[] = {
    {"p0",95u,112u,m30t7p0pipeline,m30t7p0samplers,m30t7p0textures,m30t7p0scene,false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc material30techniques[] = {
    {"world_reflect_noshadow_2_0",3,0,material30technique0passes},
    {"world_reflect_shadowhw_2_0",3,1,material30technique1passes},
    {"worldnormalmap_2_0",3,2,material30technique2passes},
    {"worldnormalmap_2_0",3,3,material30technique3passes},
    {"world_reflect_shadow_2_0",3,4,material30technique4passes},
    {"world_reflect_shadow_2_0",3,5,material30technique5passes},
    {"worldnormalmap_1_1",1,0,material30technique6passes},
    {"world_fixed",0,0,material30technique7passes},
};
const MaterialDesc materials[] = {
    {"car",material0parameters,material0techniques},
    {"car_shadow_map",material1parameters,material1techniques},
    {"cardepth",material2parameters,material2techniques},
    {"fe",material3parameters,material3techniques},
    {"fe_mask",material4parameters,material4techniques},
    {"filter",material5parameters,material5techniques},
    {"glossywindow",material6parameters,material6techniques},
    {"glossywindowdepth",material7parameters,material7techniques},
    {"overbright",material8parameters,material8techniques},
    {"particles",material9parameters,material9techniques},
    {"rain_drop",material10parameters,material10techniques},
    {"runwaylight",material11parameters,material11techniques},
    {"screenfilter",material12parameters,material12techniques},
    {"shadow_cg",material13parameters,material13techniques},
    {"shadow_map_mesh_depth",material14parameters,material14techniques},
    {"shadow_map_mesh",material15parameters,material15techniques},
    {"skybox_cg",material16parameters,material16techniques},
    {"skybox",material17parameters,material17techniques},
    {"tree",material18parameters,material18techniques},
    {"treedepth",material19parameters,material19techniques},
    {"visualtreatment",material20parameters,material20techniques},
    {"world",material21parameters,material21techniques},
    {"worldbone",material22parameters,material22techniques},
    {"worlddepth",material23parameters,material23techniques},
    {"worldmin",{},material24techniques},
    {"worldnofog",material25parameters,material25techniques},
    {"worldnormalmap",material26parameters,material26techniques},
    {"worldnormalmapdepth",material27parameters,material27techniques},
    {"worldnormalmapnofog",material28parameters,material28techniques},
    {"worldprelit",material29parameters,material29techniques},
    {"worldreflect",material30parameters,material30techniques},
};

// Authored Xbox shader subset. These entries do not certify a complete profile.
const VertexInput xboxSkyInputs[] = {
    {0u,0u,0u,false},
    {5u,0u,1u,false},
    {5u,1u,2u,false},
    {10u,0u,3u,false},
};
const UniformBinding xboxSkyVertexUniforms[] = {
    {"CloudScroll",0u,0u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",0u,4u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",1u,5u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",2u,6u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",0u,8u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",1u,9u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",2u,10u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",0u,12u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",1u,13u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",2u,14u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",0u,16u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",1u,17u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",2u,18u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",3u,19u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",0u,20u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",1u,21u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",2u,22u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,24u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,25u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,26u,ScalarKind::Float,0x0u},
    {"LocalLightVec",0u,28u,ScalarKind::Float,0x0u},
    {"LocalLightVec",1u,29u,ScalarKind::Float,0x0u},
    {"LocalLightVec",2u,30u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,32u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,36u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,40u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,44u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,33u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,37u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,41u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,45u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,34u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,38u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,42u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,46u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,35u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,39u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,43u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,47u,ScalarKind::Float,0x0u},
    {"MipMapBias",0u,48u,ScalarKind::Float,0x0u},
};
const UniformBinding xboxSkyFragmentUniforms[] = {
    {"CloudIntensity",0u,0u,ScalarKind::Float,0x0u},
    {"CloudIntensity",1u,1u,ScalarKind::Float,0x0u},
    {"CloudIntensity",2u,2u,ScalarKind::Float,0x0u},
    {"CloudIntensity",3u,3u,ScalarKind::Float,0x0u},
    {"Brightness",0u,4u,ScalarKind::Float,0x0u},
    {"SkyAlphaTag",0u,8u,ScalarKind::Float,0x0u},
};
const TextureBinding xboxSkyTextures[] = {
    {16u,"diffuse_sampler",true},
    {17u,"SKY_TEXTURE_MISC_1",true},
    {18u,"SKY_TEXTURE_MISC_2",true},
    {19u,"SKY_TEXTURE_MISC_3",true},
};
const UniformBinding xboxTreesVertexUniforms[] = {
    {"AmbientColour",0u,0u,ScalarKind::Float,0x0u},
    {"AmbientColour",1u,1u,ScalarKind::Float,0x0u},
    {"AmbientColour",2u,2u,ScalarKind::Float,0x0u},
    {"AmbientColour",3u,3u,ScalarKind::Float,0x0u},
    {"DiffuseColour",0u,4u,ScalarKind::Float,0x0u},
    {"DiffuseColour",1u,5u,ScalarKind::Float,0x0u},
    {"DiffuseColour",2u,6u,ScalarKind::Float,0x0u},
    {"DiffuseColour",3u,7u,ScalarKind::Float,0x0u},
    {"FogValue",0u,8u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",0u,12u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",1u,13u,ScalarKind::Float,0x0u},
    {"Fog_Br_Plus_Bm",2u,14u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",0u,16u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",1u,17u,ScalarKind::Float,0x0u},
    {"Fog_Const_1",2u,18u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",0u,20u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",1u,21u,ScalarKind::Float,0x0u},
    {"Fog_Const_2",2u,22u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",0u,24u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",1u,25u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",2u,26u,ScalarKind::Float,0x0u},
    {"Fog_Const_3",3u,27u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",0u,28u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",1u,29u,ScalarKind::Float,0x0u},
    {"Fog_One_Over_BrBm",2u,30u,ScalarKind::Float,0x0u},
    {"LocalEyePos",0u,32u,ScalarKind::Float,0x0u},
    {"LocalEyePos",1u,33u,ScalarKind::Float,0x0u},
    {"LocalEyePos",2u,34u,ScalarKind::Float,0x0u},
    {"LocalLightVec",0u,36u,ScalarKind::Float,0x0u},
    {"LocalLightVec",1u,37u,ScalarKind::Float,0x0u},
    {"LocalLightVec",2u,38u,ScalarKind::Float,0x0u},
    {"WorldViewProj",0u,40u,ScalarKind::Float,0x0u},
    {"WorldViewProj",1u,44u,ScalarKind::Float,0x0u},
    {"WorldViewProj",2u,48u,ScalarKind::Float,0x0u},
    {"WorldViewProj",3u,52u,ScalarKind::Float,0x0u},
    {"WorldViewProj",4u,41u,ScalarKind::Float,0x0u},
    {"WorldViewProj",5u,45u,ScalarKind::Float,0x0u},
    {"WorldViewProj",6u,49u,ScalarKind::Float,0x0u},
    {"WorldViewProj",7u,53u,ScalarKind::Float,0x0u},
    {"WorldViewProj",8u,42u,ScalarKind::Float,0x0u},
    {"WorldViewProj",9u,46u,ScalarKind::Float,0x0u},
    {"WorldViewProj",10u,50u,ScalarKind::Float,0x0u},
    {"WorldViewProj",11u,54u,ScalarKind::Float,0x0u},
    {"WorldViewProj",12u,43u,ScalarKind::Float,0x0u},
    {"WorldViewProj",13u,47u,ScalarKind::Float,0x0u},
    {"WorldViewProj",14u,51u,ScalarKind::Float,0x0u},
    {"WorldViewProj",15u,55u,ScalarKind::Float,0x0u},
    {"Params",0u,56u,ScalarKind::Float,0x0u},
    {"Params",1u,57u,ScalarKind::Float,0x0u},
    {"Params",2u,58u,ScalarKind::Float,0x0u},
    {"Params",3u,59u,ScalarKind::Float,0x0u},
    {"WorldView",0u,60u,ScalarKind::Float,0x0u},
    {"WorldView",1u,64u,ScalarKind::Float,0x0u},
    {"WorldView",2u,68u,ScalarKind::Float,0x0u},
    {"WorldView",3u,72u,ScalarKind::Float,0x0u},
    {"WorldView",4u,61u,ScalarKind::Float,0x0u},
    {"WorldView",5u,65u,ScalarKind::Float,0x0u},
    {"WorldView",6u,69u,ScalarKind::Float,0x0u},
    {"WorldView",7u,73u,ScalarKind::Float,0x0u},
    {"WorldView",8u,62u,ScalarKind::Float,0x0u},
    {"WorldView",9u,66u,ScalarKind::Float,0x0u},
    {"WorldView",10u,70u,ScalarKind::Float,0x0u},
    {"WorldView",11u,74u,ScalarKind::Float,0x0u},
    {"WorldView",12u,63u,ScalarKind::Float,0x0u},
    {"WorldView",13u,67u,ScalarKind::Float,0x0u},
    {"WorldView",14u,71u,ScalarKind::Float,0x0u},
    {"WorldView",15u,75u,ScalarKind::Float,0x0u},
    {"Fog_DistanceScale",0u,76u,ScalarKind::Float,0x0u},
};
const UniformBinding xboxTreesFragmentUniforms[] = {
    {"Params",0u,0u,ScalarKind::Float,0x0u},
    {"Params",1u,1u,ScalarKind::Float,0x0u},
    {"Params",2u,2u,ScalarKind::Float,0x0u},
    {"Params",3u,3u,ScalarKind::Float,0x0u},
};
const UniformBinding xboxWorldFragmentUniforms[] = {
    {"InvShadowStrength",0u,0u,ScalarKind::Float,0x0u},
    {"ShadowMapBias",0u,4u,ScalarKind::Float,0x0u},
    {"ShadowMapScaleX",0u,8u,ScalarKind::Float,0x0u},
    {"ShadowMapScaleY",0u,12u,ScalarKind::Float,0x0u},
};
const VertexInput xboxHdrInputs[] = {{0u,0u,0u,false},{5u,0u,1u,false}};
const VertexInput xboxTreatmentInputs[] = {
    {0u,0u,0u,false},
    {5u,0u,1u,false},{5u,1u,2u,false},{5u,2u,3u,false},{5u,3u,4u,false},
    {5u,4u,5u,false},{5u,5u,6u,false},{5u,6u,7u,false},{5u,7u,8u,false},
};
// The treatment graph owns these named images and packed uniform blocks directly;
// they do not resolve through MaterialParameter records.
const TextureBinding xboxHdrTextures[] = {{16u,"SourceImage",false},{17u,"AuxiliaryImage",false}};
const TextureBinding xboxTreatmentTextures[] = {
    {16u,"SceneImage",false},{17u,"ScaledLuminance",false},{18u,"VignetteImage",false},
    {19u,"BloomImage",false},{20u,"DefocusImage",false},{21u,"DepthImage",false},
};
const PipelineBinding xboxSkyPipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"",0u,1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0u,ScalarKind::Integer}},
};
const PipelineBinding xboxTreesOpaquePipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"",0u,1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"",0u,192u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"",0u,1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0u,ScalarKind::Integer}},
};
const PipelineBinding xboxTreesBlendPipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"",0u,4u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"",0u,5u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0u,ScalarKind::Integer}},
};
// Registry for prepared subsets only: ProfileTechnique continues to gate Xbox.
const PassDesc xboxSkyPasses[] = {
    {"p0",115u,116u,xboxSkyPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxTreesPasses[] = {
    {"p0",117u,118u,xboxTreesOpaquePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p1",117u,118u,xboxTreesBlendPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const UniformBinding xboxWorldVertexFields[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0u},
    {"WorldView",0u,16u,ScalarKind::Float,0u},
    {"WorldView",1u,20u,ScalarKind::Float,0u},
    {"WorldView",2u,24u,ScalarKind::Float,0u},
    {"WorldView",3u,28u,ScalarKind::Float,0u},
    {"WorldView",4u,17u,ScalarKind::Float,0u},
    {"WorldView",5u,21u,ScalarKind::Float,0u},
    {"WorldView",6u,25u,ScalarKind::Float,0u},
    {"WorldView",7u,29u,ScalarKind::Float,0u},
    {"WorldView",8u,18u,ScalarKind::Float,0u},
    {"WorldView",9u,22u,ScalarKind::Float,0u},
    {"WorldView",10u,26u,ScalarKind::Float,0u},
    {"WorldView",11u,30u,ScalarKind::Float,0u},
    {"WorldView",12u,19u,ScalarKind::Float,0u},
    {"WorldView",13u,23u,ScalarKind::Float,0u},
    {"WorldView",14u,27u,ScalarKind::Float,0u},
    {"WorldView",15u,31u,ScalarKind::Float,0u},
    {"ShadowTransform",0u,32u,ScalarKind::Float,0u},
    {"ShadowTransform",1u,36u,ScalarKind::Float,0u},
    {"ShadowTransform",2u,40u,ScalarKind::Float,0u},
    {"ShadowTransform",3u,44u,ScalarKind::Float,0u},
    {"ShadowTransform",4u,33u,ScalarKind::Float,0u},
    {"ShadowTransform",5u,37u,ScalarKind::Float,0u},
    {"ShadowTransform",6u,41u,ScalarKind::Float,0u},
    {"ShadowTransform",7u,45u,ScalarKind::Float,0u},
    {"ShadowTransform",8u,34u,ScalarKind::Float,0u},
    {"ShadowTransform",9u,38u,ScalarKind::Float,0u},
    {"ShadowTransform",10u,42u,ScalarKind::Float,0u},
    {"ShadowTransform",11u,46u,ScalarKind::Float,0u},
    {"ShadowTransform",12u,35u,ScalarKind::Float,0u},
    {"ShadowTransform",13u,39u,ScalarKind::Float,0u},
    {"ShadowTransform",14u,43u,ScalarKind::Float,0u},
    {"ShadowTransform",15u,47u,ScalarKind::Float,0u},
    {"AmbientColour",0u,48u,ScalarKind::Float,0u},
    {"AmbientColour",1u,49u,ScalarKind::Float,0u},
    {"AmbientColour",2u,50u,ScalarKind::Float,0u},
    {"AmbientColour",3u,51u,ScalarKind::Float,0u},
    {"DiffuseColour",0u,52u,ScalarKind::Float,0u},
    {"DiffuseColour",1u,53u,ScalarKind::Float,0u},
    {"DiffuseColour",2u,54u,ScalarKind::Float,0u},
    {"DiffuseColour",3u,55u,ScalarKind::Float,0u},
    {"LocalLightVec",0u,56u,ScalarKind::Float,0u},
    {"LocalLightVec",1u,57u,ScalarKind::Float,0u},
    {"LocalLightVec",2u,58u,ScalarKind::Float,0u},
    {"LocalEyePos",0u,60u,ScalarKind::Float,0u},
    {"LocalEyePos",1u,61u,ScalarKind::Float,0u},
    {"LocalEyePos",2u,62u,ScalarKind::Float,0u},
    {"TextureOffset",0u,64u,ScalarKind::Float,0u},
    {"TextureOffset",1u,65u,ScalarKind::Float,0u},
    {"TextureOffset",2u,66u,ScalarKind::Float,0u},
    {"TextureOffset",3u,67u,ScalarKind::Float,0u},
    {"MipMapBias",0u,68u,ScalarKind::Float,0u},
    {"Fog_Br_Plus_Bm",0u,72u,ScalarKind::Float,0u},
    {"Fog_Br_Plus_Bm",1u,73u,ScalarKind::Float,0u},
    {"Fog_Br_Plus_Bm",2u,74u,ScalarKind::Float,0u},
    {"Fog_One_Over_BrBm",0u,76u,ScalarKind::Float,0u},
    {"Fog_One_Over_BrBm",1u,77u,ScalarKind::Float,0u},
    {"Fog_One_Over_BrBm",2u,78u,ScalarKind::Float,0u},
    {"Fog_Const_1",0u,80u,ScalarKind::Float,0u},
    {"Fog_Const_1",1u,81u,ScalarKind::Float,0u},
    {"Fog_Const_1",2u,82u,ScalarKind::Float,0u},
    {"Fog_Const_2",0u,84u,ScalarKind::Float,0u},
    {"Fog_Const_2",1u,85u,ScalarKind::Float,0u},
    {"Fog_Const_2",2u,86u,ScalarKind::Float,0u},
    {"Fog_Const_3",0u,88u,ScalarKind::Float,0u},
    {"Fog_Const_3",1u,89u,ScalarKind::Float,0u},
    {"Fog_Const_3",2u,90u,ScalarKind::Float,0u},
    {"Fog_Const_3",3u,91u,ScalarKind::Float,0u},
    {"Fog_DistanceScale",0u,92u,ScalarKind::Float,0u},
    {"SpecularColour",0u,96u,ScalarKind::Float,0u},
    {"SpecularColour",1u,97u,ScalarKind::Float,0u},
    {"SpecularColour",2u,98u,ScalarKind::Float,0u},
    {"SpecularColour",3u,99u,ScalarKind::Float,0u},
    {"SpecularPower",0u,100u,ScalarKind::Float,0u},
    {"Lights",0u,104u,ScalarKind::Float,0u},
    {"Lights",1u,108u,ScalarKind::Float,0u},
    {"Lights",2u,112u,ScalarKind::Float,0u},
    {"Lights",3u,116u,ScalarKind::Float,0u},
    {"Lights",4u,105u,ScalarKind::Float,0u},
    {"Lights",5u,109u,ScalarKind::Float,0u},
    {"Lights",6u,113u,ScalarKind::Float,0u},
    {"Lights",7u,117u,ScalarKind::Float,0u},
    {"Lights",8u,106u,ScalarKind::Float,0u},
    {"Lights",9u,110u,ScalarKind::Float,0u},
    {"Lights",10u,114u,ScalarKind::Float,0u},
    {"Lights",11u,118u,ScalarKind::Float,0u},
    {"Lights",12u,107u,ScalarKind::Float,0u},
    {"Lights",13u,111u,ScalarKind::Float,0u},
    {"Lights",14u,115u,ScalarKind::Float,0u},
    {"Lights",15u,119u,ScalarKind::Float,0u},
    {"Lights",16u,120u,ScalarKind::Float,0u},
    {"Lights",17u,124u,ScalarKind::Float,0u},
    {"Lights",18u,128u,ScalarKind::Float,0u},
    {"Lights",19u,132u,ScalarKind::Float,0u},
    {"Lights",20u,121u,ScalarKind::Float,0u},
    {"Lights",21u,125u,ScalarKind::Float,0u},
    {"Lights",22u,129u,ScalarKind::Float,0u},
    {"Lights",23u,133u,ScalarKind::Float,0u},
    {"Lights",24u,122u,ScalarKind::Float,0u},
    {"Lights",25u,126u,ScalarKind::Float,0u},
    {"Lights",26u,130u,ScalarKind::Float,0u},
    {"Lights",27u,134u,ScalarKind::Float,0u},
    {"Lights",28u,123u,ScalarKind::Float,0u},
    {"Lights",29u,127u,ScalarKind::Float,0u},
    {"Lights",30u,131u,ScalarKind::Float,0u},
    {"Lights",31u,135u,ScalarKind::Float,0u},
    {"Lights",32u,136u,ScalarKind::Float,0u},
    {"Lights",33u,140u,ScalarKind::Float,0u},
    {"Lights",34u,144u,ScalarKind::Float,0u},
    {"Lights",35u,148u,ScalarKind::Float,0u},
    {"Lights",36u,137u,ScalarKind::Float,0u},
    {"Lights",37u,141u,ScalarKind::Float,0u},
    {"Lights",38u,145u,ScalarKind::Float,0u},
    {"Lights",39u,149u,ScalarKind::Float,0u},
    {"Lights",40u,138u,ScalarKind::Float,0u},
    {"Lights",41u,142u,ScalarKind::Float,0u},
    {"Lights",42u,146u,ScalarKind::Float,0u},
    {"Lights",43u,150u,ScalarKind::Float,0u},
    {"Lights",44u,139u,ScalarKind::Float,0u},
    {"Lights",45u,143u,ScalarKind::Float,0u},
    {"Lights",46u,147u,ScalarKind::Float,0u},
    {"Lights",47u,151u,ScalarKind::Float,0u},
    {"Lights",48u,152u,ScalarKind::Float,0u},
    {"Lights",49u,156u,ScalarKind::Float,0u},
    {"Lights",50u,160u,ScalarKind::Float,0u},
    {"Lights",51u,164u,ScalarKind::Float,0u},
    {"Lights",52u,153u,ScalarKind::Float,0u},
    {"Lights",53u,157u,ScalarKind::Float,0u},
    {"Lights",54u,161u,ScalarKind::Float,0u},
    {"Lights",55u,165u,ScalarKind::Float,0u},
    {"Lights",56u,154u,ScalarKind::Float,0u},
    {"Lights",57u,158u,ScalarKind::Float,0u},
    {"Lights",58u,162u,ScalarKind::Float,0u},
    {"Lights",59u,166u,ScalarKind::Float,0u},
    {"Lights",60u,155u,ScalarKind::Float,0u},
    {"Lights",61u,159u,ScalarKind::Float,0u},
    {"Lights",62u,163u,ScalarKind::Float,0u},
    {"Lights",63u,167u,ScalarKind::Float,0u},
    {"Lights",64u,168u,ScalarKind::Float,0u},
    {"Lights",65u,172u,ScalarKind::Float,0u},
    {"Lights",66u,176u,ScalarKind::Float,0u},
    {"Lights",67u,180u,ScalarKind::Float,0u},
    {"Lights",68u,169u,ScalarKind::Float,0u},
    {"Lights",69u,173u,ScalarKind::Float,0u},
    {"Lights",70u,177u,ScalarKind::Float,0u},
    {"Lights",71u,181u,ScalarKind::Float,0u},
    {"Lights",72u,170u,ScalarKind::Float,0u},
    {"Lights",73u,174u,ScalarKind::Float,0u},
    {"Lights",74u,178u,ScalarKind::Float,0u},
    {"Lights",75u,182u,ScalarKind::Float,0u},
    {"Lights",76u,171u,ScalarKind::Float,0u},
    {"Lights",77u,175u,ScalarKind::Float,0u},
    {"Lights",78u,179u,ScalarKind::Float,0u},
    {"Lights",79u,183u,ScalarKind::Float,0u},
    {"Lights",80u,184u,ScalarKind::Float,0u},
    {"Lights",81u,188u,ScalarKind::Float,0u},
    {"Lights",82u,192u,ScalarKind::Float,0u},
    {"Lights",83u,196u,ScalarKind::Float,0u},
    {"Lights",84u,185u,ScalarKind::Float,0u},
    {"Lights",85u,189u,ScalarKind::Float,0u},
    {"Lights",86u,193u,ScalarKind::Float,0u},
    {"Lights",87u,197u,ScalarKind::Float,0u},
    {"Lights",88u,186u,ScalarKind::Float,0u},
    {"Lights",89u,190u,ScalarKind::Float,0u},
    {"Lights",90u,194u,ScalarKind::Float,0u},
    {"Lights",91u,198u,ScalarKind::Float,0u},
    {"Lights",92u,187u,ScalarKind::Float,0u},
    {"Lights",93u,191u,ScalarKind::Float,0u},
    {"Lights",94u,195u,ScalarKind::Float,0u},
    {"Lights",95u,199u,ScalarKind::Float,0u},
    {"ActiveAuxiliaryLight0",0u,200u,ScalarKind::Integer,0u},
    {"ActiveAuxiliaryLight1",0u,201u,ScalarKind::Integer,0u},
    {"ActiveAuxiliaryLight2",0u,202u,ScalarKind::Integer,0u},
    {"ActiveAuxiliaryLight3",0u,203u,ScalarKind::Integer,0u},
    {"ActiveAuxiliaryLight4",0u,204u,ScalarKind::Integer,0u},
    {"ActiveAuxiliaryLight5",0u,205u,ScalarKind::Integer,0u},
};
const UniformBinding xboxWorldFragmentFields[] = {
    {"Brightness",0u,0u,ScalarKind::Float,0u},
    {"ShadowMapBias",0u,4u,ScalarKind::Float,0u},
    {"ShadowMapScaleX",0u,8u,ScalarKind::Float,0u},
    {"ShadowMapScaleY",0u,12u,ScalarKind::Float,0u},
    {"ShadowMapEnabled",0u,16u,ScalarKind::Integer,0u},
    {"DiffuseColour",0u,20u,ScalarKind::Float,0u},
    {"DiffuseColour",1u,21u,ScalarKind::Float,0u},
    {"DiffuseColour",2u,22u,ScalarKind::Float,0u},
    {"DiffuseColour",3u,23u,ScalarKind::Float,0u},
    {"SpecularColour",0u,24u,ScalarKind::Float,0u},
    {"SpecularColour",1u,25u,ScalarKind::Float,0u},
    {"SpecularColour",2u,26u,ScalarKind::Float,0u},
    {"SpecularColour",3u,27u,ScalarKind::Float,0u},
    {"SpecularPower",0u,28u,ScalarKind::Float,0u},
    {"LocalLightVec",0u,32u,ScalarKind::Float,0u},
    {"LocalLightVec",1u,33u,ScalarKind::Float,0u},
    {"LocalLightVec",2u,34u,ScalarKind::Float,0u},
    {"IsParallexMapped",0u,36u,ScalarKind::Integer,0u},
    {"MipMapBias",0u,40u,ScalarKind::Float,0u},
    {"SurfaceReflection",0u,44u,ScalarKind::Float,0u},
    {"RainIntensity",0u,48u,ScalarKind::Float,0u},
    {"AmbientColour",0u,52u,ScalarKind::Float,0u},
    {"AmbientColour",1u,53u,ScalarKind::Float,0u},
    {"AmbientColour",2u,54u,ScalarKind::Float,0u},
    {"AmbientColour",3u,55u,ScalarKind::Float,0u},
    {"Lights",0u,56u,ScalarKind::Float,0u},
    {"Lights",1u,60u,ScalarKind::Float,0u},
    {"Lights",2u,64u,ScalarKind::Float,0u},
    {"Lights",3u,68u,ScalarKind::Float,0u},
    {"Lights",4u,57u,ScalarKind::Float,0u},
    {"Lights",5u,61u,ScalarKind::Float,0u},
    {"Lights",6u,65u,ScalarKind::Float,0u},
    {"Lights",7u,69u,ScalarKind::Float,0u},
    {"Lights",8u,58u,ScalarKind::Float,0u},
    {"Lights",9u,62u,ScalarKind::Float,0u},
    {"Lights",10u,66u,ScalarKind::Float,0u},
    {"Lights",11u,70u,ScalarKind::Float,0u},
    {"Lights",12u,59u,ScalarKind::Float,0u},
    {"Lights",13u,63u,ScalarKind::Float,0u},
    {"Lights",14u,67u,ScalarKind::Float,0u},
    {"Lights",15u,71u,ScalarKind::Float,0u},
    {"Lights",16u,72u,ScalarKind::Float,0u},
    {"Lights",17u,76u,ScalarKind::Float,0u},
    {"Lights",18u,80u,ScalarKind::Float,0u},
    {"Lights",19u,84u,ScalarKind::Float,0u},
    {"Lights",20u,73u,ScalarKind::Float,0u},
    {"Lights",21u,77u,ScalarKind::Float,0u},
    {"Lights",22u,81u,ScalarKind::Float,0u},
    {"Lights",23u,85u,ScalarKind::Float,0u},
    {"Lights",24u,74u,ScalarKind::Float,0u},
    {"Lights",25u,78u,ScalarKind::Float,0u},
    {"Lights",26u,82u,ScalarKind::Float,0u},
    {"Lights",27u,86u,ScalarKind::Float,0u},
    {"Lights",28u,75u,ScalarKind::Float,0u},
    {"Lights",29u,79u,ScalarKind::Float,0u},
    {"Lights",30u,83u,ScalarKind::Float,0u},
    {"Lights",31u,87u,ScalarKind::Float,0u},
    {"Lights",32u,88u,ScalarKind::Float,0u},
    {"Lights",33u,92u,ScalarKind::Float,0u},
    {"Lights",34u,96u,ScalarKind::Float,0u},
    {"Lights",35u,100u,ScalarKind::Float,0u},
    {"Lights",36u,89u,ScalarKind::Float,0u},
    {"Lights",37u,93u,ScalarKind::Float,0u},
    {"Lights",38u,97u,ScalarKind::Float,0u},
    {"Lights",39u,101u,ScalarKind::Float,0u},
    {"Lights",40u,90u,ScalarKind::Float,0u},
    {"Lights",41u,94u,ScalarKind::Float,0u},
    {"Lights",42u,98u,ScalarKind::Float,0u},
    {"Lights",43u,102u,ScalarKind::Float,0u},
    {"Lights",44u,91u,ScalarKind::Float,0u},
    {"Lights",45u,95u,ScalarKind::Float,0u},
    {"Lights",46u,99u,ScalarKind::Float,0u},
    {"Lights",47u,103u,ScalarKind::Float,0u},
    {"Lights",48u,104u,ScalarKind::Float,0u},
    {"Lights",49u,108u,ScalarKind::Float,0u},
    {"Lights",50u,112u,ScalarKind::Float,0u},
    {"Lights",51u,116u,ScalarKind::Float,0u},
    {"Lights",52u,105u,ScalarKind::Float,0u},
    {"Lights",53u,109u,ScalarKind::Float,0u},
    {"Lights",54u,113u,ScalarKind::Float,0u},
    {"Lights",55u,117u,ScalarKind::Float,0u},
    {"Lights",56u,106u,ScalarKind::Float,0u},
    {"Lights",57u,110u,ScalarKind::Float,0u},
    {"Lights",58u,114u,ScalarKind::Float,0u},
    {"Lights",59u,118u,ScalarKind::Float,0u},
    {"Lights",60u,107u,ScalarKind::Float,0u},
    {"Lights",61u,111u,ScalarKind::Float,0u},
    {"Lights",62u,115u,ScalarKind::Float,0u},
    {"Lights",63u,119u,ScalarKind::Float,0u},
    {"Lights",64u,120u,ScalarKind::Float,0u},
    {"Lights",65u,124u,ScalarKind::Float,0u},
    {"Lights",66u,128u,ScalarKind::Float,0u},
    {"Lights",67u,132u,ScalarKind::Float,0u},
    {"Lights",68u,121u,ScalarKind::Float,0u},
    {"Lights",69u,125u,ScalarKind::Float,0u},
    {"Lights",70u,129u,ScalarKind::Float,0u},
    {"Lights",71u,133u,ScalarKind::Float,0u},
    {"Lights",72u,122u,ScalarKind::Float,0u},
    {"Lights",73u,126u,ScalarKind::Float,0u},
    {"Lights",74u,130u,ScalarKind::Float,0u},
    {"Lights",75u,134u,ScalarKind::Float,0u},
    {"Lights",76u,123u,ScalarKind::Float,0u},
    {"Lights",77u,127u,ScalarKind::Float,0u},
    {"Lights",78u,131u,ScalarKind::Float,0u},
    {"Lights",79u,135u,ScalarKind::Float,0u},
    {"Lights",80u,136u,ScalarKind::Float,0u},
    {"Lights",81u,140u,ScalarKind::Float,0u},
    {"Lights",82u,144u,ScalarKind::Float,0u},
    {"Lights",83u,148u,ScalarKind::Float,0u},
    {"Lights",84u,137u,ScalarKind::Float,0u},
    {"Lights",85u,141u,ScalarKind::Float,0u},
    {"Lights",86u,145u,ScalarKind::Float,0u},
    {"Lights",87u,149u,ScalarKind::Float,0u},
    {"Lights",88u,138u,ScalarKind::Float,0u},
    {"Lights",89u,142u,ScalarKind::Float,0u},
    {"Lights",90u,146u,ScalarKind::Float,0u},
    {"Lights",91u,150u,ScalarKind::Float,0u},
    {"Lights",92u,139u,ScalarKind::Float,0u},
    {"Lights",93u,143u,ScalarKind::Float,0u},
    {"Lights",94u,147u,ScalarKind::Float,0u},
    {"Lights",95u,151u,ScalarKind::Float,0u},
    {"ActiveAuxiliaryLight0",0u,152u,ScalarKind::Integer,0u},
    {"ActiveAuxiliaryLight1",0u,153u,ScalarKind::Integer,0u},
    {"ActiveAuxiliaryLight2",0u,154u,ScalarKind::Integer,0u},
    {"ActiveAuxiliaryLight3",0u,155u,ScalarKind::Integer,0u},
    {"ActiveAuxiliaryLight4",0u,156u,ScalarKind::Integer,0u},
    {"ActiveAuxiliaryLight5",0u,157u,ScalarKind::Integer,0u},
};
const TextureBinding xboxFullWorldTextures[] = {{16u,"XboxDiffuseSampler",true},{19u,"XboxShadowSampler",true}};
const TextureBinding xboxNormalTextures[] = {{16u,"XboxDiffuseSampler",true},{17u,"XboxNormalSampler",true},{18u,"XboxSpecularSampler",true},{19u,"XboxShadowSampler",true}};
const TextureBinding xboxRoadTextures[] = {{16u,"XboxDiffuseSampler",true},{17u,"XboxNormalSampler",true},{18u,"XboxSpecularSampler",true},{19u,"XboxShadowSampler",true},{20u,"reflected_sampler",true},{21u,"XboxRainSampler",true}};
const TextureBinding xboxRoadDryTextures[] = {{16u,"XboxDiffuseSampler",true},{17u,"XboxNormalSampler",true},{18u,"XboxSpecularSampler",true},{19u,"XboxShadowSampler",true}};
const TextureBinding xboxAuxiliaryTextures[] = {{16u,"XboxDiffuseSampler",true},{17u,"XboxNormalSampler",true},{18u,"XboxSpecularSampler",true}};
const TextureBinding xboxNormalLowlodTextures[] = {{16u,"XboxDiffuseSampler",true}};
const TextureBinding xboxRoadLowlodTextures[] = {{16u,"XboxDiffuseSampler",true},{18u,"XboxSpecularSampler",true}};
const PipelineBinding xboxWorldSurfacePipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0u,ScalarKind::Integer}},
};
const PipelineBinding xboxAuxiliaryPipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"",0u,1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"",0u,1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0u,ScalarKind::Integer}},
};
const PassDesc xboxFullWorldPasses[] = {
    {"p0",125u,126u,xboxWorldSurfacePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxNormalPasses[] = {
    {"p0",127u,128u,xboxWorldSurfacePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"auxiliary_lighting",135u,136u,xboxAuxiliaryPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxDryRoadPasses[] = {
    {"p0",129u,130u,xboxWorldSurfacePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"auxiliary_lighting",135u,136u,xboxAuxiliaryPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxWetRoadPasses[] = {
    {"p0",129u,131u,xboxWorldSurfacePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"auxiliary_lighting",135u,136u,xboxAuxiliaryPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxNormalLowlodPasses[] = {
    {"p0",132u,133u,xboxWorldSurfacePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxRoadLowlodPasses[] = {
    {"p0",132u,134u,xboxWorldSurfacePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const UniformBinding xboxCarFields[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0u},
    {"WorldView",0u,16u,ScalarKind::Float,0u},
    {"WorldView",1u,20u,ScalarKind::Float,0u},
    {"WorldView",2u,24u,ScalarKind::Float,0u},
    {"WorldView",3u,28u,ScalarKind::Float,0u},
    {"WorldView",4u,17u,ScalarKind::Float,0u},
    {"WorldView",5u,21u,ScalarKind::Float,0u},
    {"WorldView",6u,25u,ScalarKind::Float,0u},
    {"WorldView",7u,29u,ScalarKind::Float,0u},
    {"WorldView",8u,18u,ScalarKind::Float,0u},
    {"WorldView",9u,22u,ScalarKind::Float,0u},
    {"WorldView",10u,26u,ScalarKind::Float,0u},
    {"WorldView",11u,30u,ScalarKind::Float,0u},
    {"WorldView",12u,19u,ScalarKind::Float,0u},
    {"WorldView",13u,23u,ScalarKind::Float,0u},
    {"WorldView",14u,27u,ScalarKind::Float,0u},
    {"WorldView",15u,31u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",0u,32u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",1u,36u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",2u,40u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",3u,44u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",4u,33u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",5u,37u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",6u,41u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",7u,45u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",8u,34u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",9u,38u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",10u,42u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",11u,46u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",12u,35u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",13u,39u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",14u,43u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",15u,47u,ScalarKind::Float,0u},
    {"LocalColourMatrix",0u,48u,ScalarKind::Float,0u},
    {"LocalColourMatrix",1u,52u,ScalarKind::Float,0u},
    {"LocalColourMatrix",2u,56u,ScalarKind::Float,0u},
    {"LocalColourMatrix",3u,60u,ScalarKind::Float,0u},
    {"LocalColourMatrix",4u,49u,ScalarKind::Float,0u},
    {"LocalColourMatrix",5u,53u,ScalarKind::Float,0u},
    {"LocalColourMatrix",6u,57u,ScalarKind::Float,0u},
    {"LocalColourMatrix",7u,61u,ScalarKind::Float,0u},
    {"LocalColourMatrix",8u,50u,ScalarKind::Float,0u},
    {"LocalColourMatrix",9u,54u,ScalarKind::Float,0u},
    {"LocalColourMatrix",10u,58u,ScalarKind::Float,0u},
    {"LocalColourMatrix",11u,62u,ScalarKind::Float,0u},
    {"LocalColourMatrix",12u,51u,ScalarKind::Float,0u},
    {"LocalColourMatrix",13u,55u,ScalarKind::Float,0u},
    {"LocalColourMatrix",14u,59u,ScalarKind::Float,0u},
    {"LocalColourMatrix",15u,63u,ScalarKind::Float,0u},
    {"ShadowTransform",0u,64u,ScalarKind::Float,0u},
    {"ShadowTransform",1u,68u,ScalarKind::Float,0u},
    {"ShadowTransform",2u,72u,ScalarKind::Float,0u},
    {"ShadowTransform",3u,76u,ScalarKind::Float,0u},
    {"ShadowTransform",4u,65u,ScalarKind::Float,0u},
    {"ShadowTransform",5u,69u,ScalarKind::Float,0u},
    {"ShadowTransform",6u,73u,ScalarKind::Float,0u},
    {"ShadowTransform",7u,77u,ScalarKind::Float,0u},
    {"ShadowTransform",8u,66u,ScalarKind::Float,0u},
    {"ShadowTransform",9u,70u,ScalarKind::Float,0u},
    {"ShadowTransform",10u,74u,ScalarKind::Float,0u},
    {"ShadowTransform",11u,78u,ScalarKind::Float,0u},
    {"ShadowTransform",12u,67u,ScalarKind::Float,0u},
    {"ShadowTransform",13u,71u,ScalarKind::Float,0u},
    {"ShadowTransform",14u,75u,ScalarKind::Float,0u},
    {"ShadowTransform",15u,79u,ScalarKind::Float,0u},
    {"LocalEyePos",0u,80u,ScalarKind::Float,0u},
    {"LocalEyePos",1u,81u,ScalarKind::Float,0u},
    {"LocalEyePos",2u,82u,ScalarKind::Float,0u},
    {"MetallicScale",0u,84u,ScalarKind::Float,0u},
    {"SpecularHotSpot",0u,88u,ScalarKind::Float,0u},
    {"DiffuseMin",0u,92u,ScalarKind::Float,0u},
    {"DiffuseMin",1u,93u,ScalarKind::Float,0u},
    {"DiffuseMin",2u,94u,ScalarKind::Float,0u},
    {"DiffuseMin",3u,95u,ScalarKind::Float,0u},
    {"DiffuseRange",0u,96u,ScalarKind::Float,0u},
    {"DiffuseRange",1u,97u,ScalarKind::Float,0u},
    {"DiffuseRange",2u,98u,ScalarKind::Float,0u},
    {"DiffuseRange",3u,99u,ScalarKind::Float,0u},
    {"SpecularMin",0u,100u,ScalarKind::Float,0u},
    {"SpecularMin",1u,101u,ScalarKind::Float,0u},
    {"SpecularMin",2u,102u,ScalarKind::Float,0u},
    {"SpecularMin",3u,103u,ScalarKind::Float,0u},
    {"SpecularRange",0u,104u,ScalarKind::Float,0u},
    {"SpecularRange",1u,105u,ScalarKind::Float,0u},
    {"SpecularRange",2u,106u,ScalarKind::Float,0u},
    {"SpecularRange",3u,107u,ScalarKind::Float,0u},
    {"EnvmapMin",0u,108u,ScalarKind::Float,0u},
    {"EnvmapMin",1u,109u,ScalarKind::Float,0u},
    {"EnvmapMin",2u,110u,ScalarKind::Float,0u},
    {"EnvmapMin",3u,111u,ScalarKind::Float,0u},
    {"EnvmapRange",0u,112u,ScalarKind::Float,0u},
    {"EnvmapRange",1u,113u,ScalarKind::Float,0u},
    {"EnvmapRange",2u,114u,ScalarKind::Float,0u},
    {"EnvmapRange",3u,115u,ScalarKind::Float,0u},
    {"SpecularPower",0u,116u,ScalarKind::Float,0u},
    {"EnvmapPower",0u,120u,ScalarKind::Float,0u},
    {"ShadowColour",0u,124u,ScalarKind::Float,0u},
    {"ShadowColour",1u,125u,ScalarKind::Float,0u},
    {"ShadowColour",2u,126u,ScalarKind::Float,0u},
    {"ShadowColour",3u,127u,ScalarKind::Float,0u},
    {"DoCarShadowMap",0u,128u,ScalarKind::Integer,0u},
    {"ShadowMapEnabled",0u,132u,ScalarKind::Integer,0u},
    {"ShadowMapBias",0u,136u,ScalarKind::Float,0u},
    {"ShadowMapScaleX",0u,140u,ScalarKind::Float,0u},
    {"ShadowMapScaleY",0u,144u,ScalarKind::Float,0u},
    {"RVMWorldBrightness",0u,148u,ScalarKind::Float,0u},
    {"Desaturation",0u,152u,ScalarKind::Float,0u},
    {"Coeffs0",0u,156u,ScalarKind::Float,0u},
    {"Coeffs0",1u,157u,ScalarKind::Float,0u},
    {"Coeffs0",2u,158u,ScalarKind::Float,0u},
    {"Coeffs0",3u,159u,ScalarKind::Float,0u},
    {"Coeffs1",0u,160u,ScalarKind::Float,0u},
    {"Coeffs1",1u,161u,ScalarKind::Float,0u},
    {"Coeffs1",2u,162u,ScalarKind::Float,0u},
    {"Coeffs1",3u,163u,ScalarKind::Float,0u},
    {"Coeffs2",0u,164u,ScalarKind::Float,0u},
    {"Coeffs2",1u,165u,ScalarKind::Float,0u},
    {"Coeffs2",2u,166u,ScalarKind::Float,0u},
    {"Coeffs2",3u,167u,ScalarKind::Float,0u},
    {"Coeffs3",0u,168u,ScalarKind::Float,0u},
    {"Coeffs3",1u,169u,ScalarKind::Float,0u},
    {"Coeffs3",2u,170u,ScalarKind::Float,0u},
    {"Coeffs3",3u,171u,ScalarKind::Float,0u},
    {"CombinedBrightness",0u,172u,ScalarKind::Float,0u},
};
const TextureBinding xboxCarTextures[] = {{16u,"XboxDiffuseSampler",true},{17u,"XboxEnvironmentSampler",true},{18u,"XboxVolumeSampler",true},{19u,"XboxShadowSampler",true},{20u,"XboxShadowMaskSampler",true}};
const TextureBinding xboxCarNormalTextures[] = {{16u,"XboxDiffuseSampler",true},{17u,"XboxEnvironmentSampler",true},{18u,"XboxVolumeSampler",true},{19u,"XboxShadowSampler",true},{21u,"XboxNormalSampler",true}};
const TextureBinding xboxCarLowlodTextures[] = {{16u,"XboxDiffuseSampler",true},{17u,"XboxEnvironmentSampler",true},{19u,"XboxShadowSampler",true},{20u,"XboxShadowMaskSampler",true}};
const TextureBinding xboxCarNormalLowlodTextures[] = {{16u,"XboxDiffuseSampler",true},{17u,"XboxEnvironmentSampler",true}};
const TextureBinding xboxCarRvmTextures[] = {{16u,"XboxDiffuseSampler",true},{17u,"XboxEnvironmentSampler",true}};
const TextureBinding xboxCarRvmNoCubeTextures[] = {{16u,"XboxDiffuseSampler",true},{22u,"XboxMiscSampler",true}};
const PipelineBinding xboxRvmPipeline[] = {
    {gpu::PipelineProperty::AlphaTest,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"",0u,1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"",0u,4u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"",0u,5u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"",0u,0u,ScalarKind::Integer}},
};
const PassDesc xboxCarPasses[] = {{"p0",137u,138u,xboxWorldSurfacePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
const PassDesc xboxCarNormalPasses[] = {{"p0",139u,140u,xboxWorldSurfacePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
const PassDesc xboxCarLowlodPasses[] = {{"p0",141u,142u,xboxWorldSurfacePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
const PassDesc xboxCarNormalLowlodPasses[] = {{"p0",143u,144u,xboxWorldSurfacePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
const PassDesc xboxCarRvmPasses[] = {{"p0",145u,146u,xboxRvmPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
const PassDesc xboxCarRvmNoCubePasses[] = {{"p0",145u,147u,xboxRvmPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
const UniformBinding xboxglassVertFields[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0u},
    {"WorldView",0u,16u,ScalarKind::Float,0u},
    {"WorldView",1u,20u,ScalarKind::Float,0u},
    {"WorldView",2u,24u,ScalarKind::Float,0u},
    {"WorldView",3u,28u,ScalarKind::Float,0u},
    {"WorldView",4u,17u,ScalarKind::Float,0u},
    {"WorldView",5u,21u,ScalarKind::Float,0u},
    {"WorldView",6u,25u,ScalarKind::Float,0u},
    {"WorldView",7u,29u,ScalarKind::Float,0u},
    {"WorldView",8u,18u,ScalarKind::Float,0u},
    {"WorldView",9u,22u,ScalarKind::Float,0u},
    {"WorldView",10u,26u,ScalarKind::Float,0u},
    {"WorldView",11u,30u,ScalarKind::Float,0u},
    {"WorldView",12u,19u,ScalarKind::Float,0u},
    {"WorldView",13u,23u,ScalarKind::Float,0u},
    {"WorldView",14u,27u,ScalarKind::Float,0u},
    {"WorldView",15u,31u,ScalarKind::Float,0u},
    {"ShadowTransform",0u,32u,ScalarKind::Float,0u},
    {"ShadowTransform",1u,36u,ScalarKind::Float,0u},
    {"ShadowTransform",2u,40u,ScalarKind::Float,0u},
    {"ShadowTransform",3u,44u,ScalarKind::Float,0u},
    {"ShadowTransform",4u,33u,ScalarKind::Float,0u},
    {"ShadowTransform",5u,37u,ScalarKind::Float,0u},
    {"ShadowTransform",6u,41u,ScalarKind::Float,0u},
    {"ShadowTransform",7u,45u,ScalarKind::Float,0u},
    {"ShadowTransform",8u,34u,ScalarKind::Float,0u},
    {"ShadowTransform",9u,38u,ScalarKind::Float,0u},
    {"ShadowTransform",10u,42u,ScalarKind::Float,0u},
    {"ShadowTransform",11u,46u,ScalarKind::Float,0u},
    {"ShadowTransform",12u,35u,ScalarKind::Float,0u},
    {"ShadowTransform",13u,39u,ScalarKind::Float,0u},
    {"ShadowTransform",14u,43u,ScalarKind::Float,0u},
    {"ShadowTransform",15u,47u,ScalarKind::Float,0u},
    {"AmbientColour",0u,48u,ScalarKind::Float,0u},
    {"AmbientColour",1u,49u,ScalarKind::Float,0u},
    {"AmbientColour",2u,50u,ScalarKind::Float,0u},
    {"AmbientColour",3u,51u,ScalarKind::Float,0u},
    {"DiffuseColour",0u,52u,ScalarKind::Float,0u},
    {"DiffuseColour",1u,53u,ScalarKind::Float,0u},
    {"DiffuseColour",2u,54u,ScalarKind::Float,0u},
    {"DiffuseColour",3u,55u,ScalarKind::Float,0u},
    {"LocalLightVec",0u,56u,ScalarKind::Float,0u},
    {"LocalLightVec",1u,57u,ScalarKind::Float,0u},
    {"LocalLightVec",2u,58u,ScalarKind::Float,0u},
    {"LocalEyePos",0u,60u,ScalarKind::Float,0u},
    {"LocalEyePos",1u,61u,ScalarKind::Float,0u},
    {"LocalEyePos",2u,62u,ScalarKind::Float,0u},
    {"Fog_Br_Plus_Bm",0u,64u,ScalarKind::Float,0u},
    {"Fog_Br_Plus_Bm",1u,65u,ScalarKind::Float,0u},
    {"Fog_Br_Plus_Bm",2u,66u,ScalarKind::Float,0u},
    {"Fog_One_Over_BrBm",0u,68u,ScalarKind::Float,0u},
    {"Fog_One_Over_BrBm",1u,69u,ScalarKind::Float,0u},
    {"Fog_One_Over_BrBm",2u,70u,ScalarKind::Float,0u},
    {"Fog_Const_1",0u,72u,ScalarKind::Float,0u},
    {"Fog_Const_1",1u,73u,ScalarKind::Float,0u},
    {"Fog_Const_1",2u,74u,ScalarKind::Float,0u},
    {"Fog_Const_2",0u,76u,ScalarKind::Float,0u},
    {"Fog_Const_2",1u,77u,ScalarKind::Float,0u},
    {"Fog_Const_2",2u,78u,ScalarKind::Float,0u},
    {"Fog_Const_3",0u,80u,ScalarKind::Float,0u},
    {"Fog_Const_3",1u,81u,ScalarKind::Float,0u},
    {"Fog_Const_3",2u,82u,ScalarKind::Float,0u},
    {"Fog_Const_3",3u,83u,ScalarKind::Float,0u},
    {"Fog_DistanceScale",0u,84u,ScalarKind::Float,0u},
};
const UniformBinding xboxglassFragFields[] = {
    {"Brightness",0u,0u,ScalarKind::Float,0u},
    {"ShadowMapBias",0u,4u,ScalarKind::Float,0u},
    {"ShadowMapScaleX",0u,8u,ScalarKind::Float,0u},
    {"ShadowMapScaleY",0u,12u,ScalarKind::Float,0u},
    {"ShadowMapEnabled",0u,16u,ScalarKind::Integer,0u},
};
const UniformBinding xboxparticlesVertFields[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0u},
    {"ShadowTransform",0u,16u,ScalarKind::Float,0u},
    {"ShadowTransform",1u,20u,ScalarKind::Float,0u},
    {"ShadowTransform",2u,24u,ScalarKind::Float,0u},
    {"ShadowTransform",3u,28u,ScalarKind::Float,0u},
    {"ShadowTransform",4u,17u,ScalarKind::Float,0u},
    {"ShadowTransform",5u,21u,ScalarKind::Float,0u},
    {"ShadowTransform",6u,25u,ScalarKind::Float,0u},
    {"ShadowTransform",7u,29u,ScalarKind::Float,0u},
    {"ShadowTransform",8u,18u,ScalarKind::Float,0u},
    {"ShadowTransform",9u,22u,ScalarKind::Float,0u},
    {"ShadowTransform",10u,26u,ScalarKind::Float,0u},
    {"ShadowTransform",11u,30u,ScalarKind::Float,0u},
    {"ShadowTransform",12u,19u,ScalarKind::Float,0u},
    {"ShadowTransform",13u,23u,ScalarKind::Float,0u},
    {"ShadowTransform",14u,27u,ScalarKind::Float,0u},
    {"ShadowTransform",15u,31u,ScalarKind::Float,0u},
    {"TextureOffset",0u,32u,ScalarKind::Float,0u},
    {"TextureOffset",1u,33u,ScalarKind::Float,0u},
    {"TextureOffset",2u,34u,ScalarKind::Float,0u},
    {"TextureOffset",3u,35u,ScalarKind::Float,0u},
};
const UniformBinding xboxparticlesFragFields[] = {
    {"Brightness",0u,0u,ScalarKind::Float,0u},
    {"ShadowMapBias",0u,4u,ScalarKind::Float,0u},
    {"ShadowMapScaleX",0u,8u,ScalarKind::Float,0u},
    {"ShadowMapScaleY",0u,12u,ScalarKind::Float,0u},
    {"ShadowMapEnabled",0u,16u,ScalarKind::Integer,0u},
};
const UniformBinding xboxparticlesNoshadowFragFields[] = {
    {"Brightness",0u,0u,ScalarKind::Float,0u},
};
const UniformBinding xboxrainFragFields[] = {
    {"LocalCenter",0u,0u,ScalarKind::Float,0u},
    {"LocalCenter",1u,1u,ScalarKind::Float,0u},
    {"LocalCenter",2u,2u,ScalarKind::Float,0u},
    {"LocalCenter",3u,3u,ScalarKind::Float,0u},
    {"BaseAlphaRef",0u,4u,ScalarKind::Float,0u},
    {"BaseAlphaRef",1u,5u,ScalarKind::Float,0u},
    {"BaseAlphaRef",2u,6u,ScalarKind::Float,0u},
    {"BaseAlphaRef",3u,7u,ScalarKind::Float,0u},
};
const VertexInput xboxParticleInputs[] = {{0u,0u,0u,false},{10u,0u,2u,false},{5u,0u,3u,false}};
const TextureBinding xboxGlassTextures[] = {{16u,"XboxDiffuseSampler",true},{19u,"XboxShadowSampler",true},{20u,"XboxWindowSampler",true}};
const TextureBinding xboxParticleTextures[] = {{16u,"XboxDiffuseSampler",true},{19u,"XboxShadowSampler",true}};
const TextureBinding xboxParticleNoshadowTextures[] = {{16u,"XboxDiffuseSampler",true}};
const TextureBinding xboxRainTextures[] = {{16u,"XboxDiffuseSampler",true},{17u,"XboxBackgroundSampler",true},{18u,"XboxOpacitySampler",true}};
const PipelineBinding xboxParticlePipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0u,ScalarKind::Integer}},
};
const PipelineBinding xboxParticleNoshadowPipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::DepthWrite,{"",0u,0u,ScalarKind::Integer}},
};
const PipelineBinding xboxRainPipeline[] = {
    {gpu::PipelineProperty::BlendEnabled,{"",0u,1u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"",0u,4u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"",0u,5u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0u,ScalarKind::Integer}},
};
const PassDesc xboxGlassPasses[] = {{"p0",148u,149u,xboxWorldSurfacePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
const PassDesc xboxParticlePasses[] = {{"p0",150u,151u,xboxParticlePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
const PassDesc xboxParticleNoshadowPasses[] = {{"p0",150u,152u,xboxParticleNoshadowPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
const PassDesc xboxRainPasses[] = {{"p0",153u,154u,xboxRainPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
const UniformBinding grassVFields[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0u},
    {"World",0u,16u,ScalarKind::Float,0u},
    {"World",1u,20u,ScalarKind::Float,0u},
    {"World",2u,24u,ScalarKind::Float,0u},
    {"World",3u,28u,ScalarKind::Float,0u},
    {"World",4u,17u,ScalarKind::Float,0u},
    {"World",5u,21u,ScalarKind::Float,0u},
    {"World",6u,25u,ScalarKind::Float,0u},
    {"World",7u,29u,ScalarKind::Float,0u},
    {"World",8u,18u,ScalarKind::Float,0u},
    {"World",9u,22u,ScalarKind::Float,0u},
    {"World",10u,26u,ScalarKind::Float,0u},
    {"World",11u,30u,ScalarKind::Float,0u},
    {"World",12u,19u,ScalarKind::Float,0u},
    {"World",13u,23u,ScalarKind::Float,0u},
    {"World",14u,27u,ScalarKind::Float,0u},
    {"World",15u,31u,ScalarKind::Float,0u},
    {"ShadowTransform",0u,32u,ScalarKind::Float,0u},
    {"ShadowTransform",1u,36u,ScalarKind::Float,0u},
    {"ShadowTransform",2u,40u,ScalarKind::Float,0u},
    {"ShadowTransform",3u,44u,ScalarKind::Float,0u},
    {"ShadowTransform",4u,33u,ScalarKind::Float,0u},
    {"ShadowTransform",5u,37u,ScalarKind::Float,0u},
    {"ShadowTransform",6u,41u,ScalarKind::Float,0u},
    {"ShadowTransform",7u,45u,ScalarKind::Float,0u},
    {"ShadowTransform",8u,34u,ScalarKind::Float,0u},
    {"ShadowTransform",9u,38u,ScalarKind::Float,0u},
    {"ShadowTransform",10u,42u,ScalarKind::Float,0u},
    {"ShadowTransform",11u,46u,ScalarKind::Float,0u},
    {"ShadowTransform",12u,35u,ScalarKind::Float,0u},
    {"ShadowTransform",13u,39u,ScalarKind::Float,0u},
    {"ShadowTransform",14u,43u,ScalarKind::Float,0u},
    {"ShadowTransform",15u,47u,ScalarKind::Float,0u},
    {"LocalEyePos",0u,48u,ScalarKind::Float,0u},
    {"LocalEyePos",1u,49u,ScalarKind::Float,0u},
    {"LocalEyePos",2u,50u,ScalarKind::Float,0u},
    {"LocalLightVec",0u,52u,ScalarKind::Float,0u},
    {"LocalLightVec",1u,53u,ScalarKind::Float,0u},
    {"LocalLightVec",2u,54u,ScalarKind::Float,0u},
    {"AmbientColour",0u,56u,ScalarKind::Float,0u},
    {"AmbientColour",1u,57u,ScalarKind::Float,0u},
    {"AmbientColour",2u,58u,ScalarKind::Float,0u},
    {"AmbientColour",3u,59u,ScalarKind::Float,0u},
    {"DiffuseColour",0u,60u,ScalarKind::Float,0u},
    {"DiffuseColour",1u,61u,ScalarKind::Float,0u},
    {"DiffuseColour",2u,62u,ScalarKind::Float,0u},
    {"DiffuseColour",3u,63u,ScalarKind::Float,0u},
    {"GRASSHEIGHT",0u,64u,ScalarKind::Float,0u},
    {"MAXSHELLS",0u,68u,ScalarKind::Float,0u},
    {"LODSTART",0u,72u,ScalarKind::Float,0u},
    {"DIFFUSESPACE",0u,76u,ScalarKind::Float,0u},
    {"SCRUFF",0u,80u,ScalarKind::Float,0u},
    {"LOWNOISESPACE",0u,84u,ScalarKind::Float,0u},
    {"NOISESPACE",0u,88u,ScalarKind::Float,0u},
    {"CURLTIGHTNESS",0u,92u,ScalarKind::Float,0u},
};
const UniformBinding grassFFields[] = {
    {"MAXSHELLS",0u,0u,ScalarKind::Float,0u},
    {"NOISEMIPMAPBIAS",0u,4u,ScalarKind::Float,0u},
    {"DIFFUSEMIPMAPBIAS",0u,8u,ScalarKind::Float,0u},
    {"LOWNOISEINTENSITY",0u,12u,ScalarKind::Float,0u},
    {"SpecularPower",0u,16u,ScalarKind::Float,0u},
    {"IS_PARALLEX_MAPPED",0u,20u,ScalarKind::Integer,0u},
    {"GRASSCOLOUR",0u,24u,ScalarKind::Float,0u},
    {"GRASSCOLOUR",1u,25u,ScalarKind::Float,0u},
    {"GRASSCOLOUR",2u,26u,ScalarKind::Float,0u},
    {"GRASSCOLOUR",3u,27u,ScalarKind::Float,0u},
    {"LocalLightVec",0u,28u,ScalarKind::Float,0u},
    {"LocalLightVec",1u,29u,ScalarKind::Float,0u},
    {"LocalLightVec",2u,30u,ScalarKind::Float,0u},
    {"DiffuseColour",0u,32u,ScalarKind::Float,0u},
    {"DiffuseColour",1u,33u,ScalarKind::Float,0u},
    {"DiffuseColour",2u,34u,ScalarKind::Float,0u},
    {"DiffuseColour",3u,35u,ScalarKind::Float,0u},
    {"SpecularColour",0u,36u,ScalarKind::Float,0u},
    {"SpecularColour",1u,37u,ScalarKind::Float,0u},
    {"SpecularColour",2u,38u,ScalarKind::Float,0u},
    {"SpecularColour",3u,39u,ScalarKind::Float,0u},
    {"ShadowMapBias",0u,40u,ScalarKind::Float,0u},
    {"ShadowMapScaleX",0u,44u,ScalarKind::Float,0u},
    {"ShadowMapScaleY",0u,48u,ScalarKind::Float,0u},
    {"ShadowMapEnabled",0u,52u,ScalarKind::Integer,0u},
};
// Source 4.2 grass.fx: VertexShaderGrass never reads VS_INPUT.tangent;
// only VertexShaderGrassTransition transforms lighting into tangent space.
const VertexInput xboxGrassInputs[] = {{0u,0u,0u,false},{3u,0u,1u,false},{10u,0u,2u,false},{5u,0u,3u,false}};
const VertexInput xboxGrassTransitionInputs[] = {{0u,0u,0u,false},{3u,0u,1u,false},{10u,0u,2u,false},{5u,0u,3u,false},{6u,0u,4u,false}};
const TextureBinding xboxGrassTextures[]={{16u,"XboxGrassDiffuseSampler",true},{19u,"XboxGrassShadowSampler",true},{20u,"XboxGrassVolumeSampler",true},{21u,"XboxGrassNoiseSampler",true}};
const TextureBinding xboxGrassFirstTextures[]={{16u,"XboxGrassDiffuseSampler",true},{17u,"XboxGrassNormalSampler",true},{18u,"XboxGrassSpecularSampler",true},{19u,"XboxGrassShadowSampler",true},{20u,"XboxGrassVolumeSampler",true},{21u,"XboxGrassNoiseSampler",true},{22u,"XboxGrassOpacitySampler",true}};
const TextureBinding xboxGrassMultiTextures[]={{16u,"XboxGrassDiffuseSampler",true},{19u,"XboxGrassShadowSampler",true},{20u,"XboxGrassVolumeSampler",true},{21u,"XboxGrassNoiseSampler",true},{22u,"XboxGrassOpacitySampler",true}};
const SamplerPropertyBinding xboxGrassVolumeSampler[]={{gpu::SamplerProperty::AddressU,{"",0u,0u,ScalarKind::Integer}},{gpu::SamplerProperty::AddressV,{"",0u,0u,ScalarKind::Integer}},{gpu::SamplerProperty::AddressW,{"",0u,0u,ScalarKind::Integer}},{gpu::SamplerProperty::MinFilter,{"",0u,1u,ScalarKind::Integer}},{gpu::SamplerProperty::MagFilter,{"",0u,1u,ScalarKind::Integer}},{gpu::SamplerProperty::MipFilter,{"",0u,2u,ScalarKind::Integer}}};
const SamplerPropertyBinding xboxGrassOpacitySampler[]={{gpu::SamplerProperty::AddressU,{"BaseAddressU",0u,0u,ScalarKind::Integer}},{gpu::SamplerProperty::AddressV,{"BaseAddressV",0u,0u,ScalarKind::Integer}},{gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0u,ScalarKind::Integer}},{gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0u,ScalarKind::Integer}},{gpu::SamplerProperty::MipFilter,{"",0u,0u,ScalarKind::Integer}}};
const std::uint32_t xboxGrassDefaultGRASSHEIGHT[]={0x3c23d70au};
const std::uint32_t xboxGrassDefaultLODSTART[]={0x406ccccdu};
const std::uint32_t xboxGrassDefaultDIFFUSESPACE[]={0x3f800000u};
const std::uint32_t xboxGrassDefaultSCRUFF[]={0x3d072b02u};
const std::uint32_t xboxGrassDefaultLOWNOISESPACE[]={0x3c03126fu};
const std::uint32_t xboxGrassDefaultNOISESPACE[]={0x40000000u};
const std::uint32_t xboxGrassDefaultCURLTIGHTNESS[]={0x3f866666u};
const std::uint32_t xboxGrassDefaultNOISEMIPMAPBIAS[]={0xc0000000u};
const std::uint32_t xboxGrassDefaultDIFFUSEMIPMAPBIAS[]={0xc0b00000u};
const std::uint32_t xboxGrassDefaultLOWNOISEINTENSITY[]={0x3d0f5c29u};
const std::uint32_t xboxGrassDefaultGRASSCOLOUR[]={0x3f208312u,0x3f666666u,0x3f208312u,0x3f800000u};
const ParameterDesc xboxGrassParameters[] = {
    // ASI SetGrassMaterial publishes these source semantic values. The current
    // supplied default shader entry points do not consume them as uniforms.
    {"LODRAMP","LODRAMP",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"GRASSGAMMA","GRASSGAMMA",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,{},"",{}},
    {"World","LOCALWORLD",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,{},"",{}},
    {"ShadowTransform","SHADOWTRANSFORM",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,{},"",{}},
    {"LocalEyePos","LOCALEYEPOS",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,{},"",{}},
    {"LocalLightVec","LOCALLIGHTDIRVEC",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,{},"",{}},
    {"AmbientColour","AMBIENTCOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"DiffuseColour","DIFFUSECOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"GRASSHEIGHT","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,xboxGrassDefaultGRASSHEIGHT,"",{}},
    {"MAXSHELLS","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"LODSTART","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,xboxGrassDefaultLODSTART,"",{}},
    {"DIFFUSESPACE","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,xboxGrassDefaultDIFFUSESPACE,"",{}},
    {"SCRUFF","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,xboxGrassDefaultSCRUFF,"",{}},
    {"LOWNOISESPACE","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,xboxGrassDefaultLOWNOISESPACE,"",{}},
    {"NOISESPACE","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,xboxGrassDefaultNOISESPACE,"",{}},
    {"CURLTIGHTNESS","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,xboxGrassDefaultCURLTIGHTNESS,"",{}},
    {"NOISEMIPMAPBIAS","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,xboxGrassDefaultNOISEMIPMAPBIAS,"",{}},
    {"DIFFUSEMIPMAPBIAS","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,xboxGrassDefaultDIFFUSEMIPMAPBIAS,"",{}},
    {"LOWNOISEINTENSITY","",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,xboxGrassDefaultLOWNOISEINTENSITY,"",{}},
    {"SpecularPower","SPECULARPOWER",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"IS_PARALLEX_MAPPED","",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"GRASSCOLOUR","",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,xboxGrassDefaultGRASSCOLOUR,"",{}},
    {"SpecularColour","SPECULARCOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"ShadowMapBias","SHADOWMAP_BIAS",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapScaleX","SHADOWMAP_SCALE_X",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapScaleY","SHADOWMAP_SCALE_Y",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"ShadowMapEnabled","SHADOWMAP_ENABLED",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,false,{},"",{}},
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressU","BASEADDRESSU",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressV","BASEADDRESSV",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"GrassDiffuseTexture","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"XboxGrassDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"GrassDiffuseTexture",xboxNormalSampler},
    {"GrassNormalTexture","NormalMapTexture",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"XboxGrassNormalSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"GrassNormalTexture",xboxNormalSampler},
    {"GrassSpecularTexture","SPECULARMAPTEXTURE",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"XboxGrassSpecularSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"GrassSpecularTexture",xboxNormalSampler},
    {"GrassShadowTexture","SHADOWMAP",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"XboxGrassShadowSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"GrassShadowTexture",xboxDepthSampler},
    {"GrassVolumeTexture","VolumeMapTexture",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"XboxGrassVolumeSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"GrassVolumeTexture",xboxGrassVolumeSampler},
    {"GrassNoiseTexture","Noise2D",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"XboxGrassNoiseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"GrassNoiseTexture",xboxRainSampler},
    {"GrassOpacityTexture","OpacityMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"XboxGrassOpacitySampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"GrassOpacityTexture",xboxGrassOpacitySampler},

};
const PipelineBinding xboxGrassFirstPipeline[] = {
    {gpu::PipelineProperty::FogEnabled,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0u,ScalarKind::Integer}},
{gpu::PipelineProperty::DepthWrite,{"",0u,1u,ScalarKind::Integer}}};
const PipelineBinding xboxGrassTransitionFirstPipeline[]={
    {gpu::PipelineProperty::FogEnabled,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0u,ScalarKind::Integer}},
{gpu::PipelineProperty::BlendSource,{"",0u,1u,ScalarKind::Integer}},{gpu::PipelineProperty::BlendDestination,{"",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::DepthWrite,{"",0u,1u,ScalarKind::Integer}}};
const PipelineBinding xboxGrassAddPipeline[]={
    {gpu::PipelineProperty::FogEnabled,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0u,ScalarKind::Integer}},
{gpu::PipelineProperty::BlendEnabled,{"",0u,1u,ScalarKind::Integer}},{gpu::PipelineProperty::BlendSource,{"",0u,1u,ScalarKind::Integer}},{gpu::PipelineProperty::BlendDestination,{"",0u,1u,ScalarKind::Integer}},{gpu::PipelineProperty::DepthWrite,{"",0u,0u,ScalarKind::Integer}}};
const PassDesc xboxGrassPasses[]={
    {"p0",155u,165u,xboxGrassFirstPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p1",156u,166u,xboxGrassAddPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p2",157u,167u,xboxGrassAddPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p3",158u,168u,xboxGrassAddPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p4",159u,169u,xboxGrassAddPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxGrassTransitionPasses[]={
    {"p0",160u,171u,xboxGrassTransitionFirstPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p1",156u,172u,xboxGrassAddPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p2",157u,173u,xboxGrassAddPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p3",158u,174u,xboxGrassAddPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p4",159u,175u,xboxGrassAddPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxGrassTransitionNoNormalmapPasses[]={
    // grass.fx's no-normalmap pixel path does not consume tangent Light/View.
    {"p0",155u,170u,xboxGrassTransitionFirstPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p1",156u,172u,xboxGrassAddPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p2",157u,173u,xboxGrassAddPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p3",158u,174u,xboxGrassAddPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p4",159u,175u,xboxGrassAddPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc xboxGrassTechniques[]={{"Grass",1,0,xboxGrassPasses},{"GrassTransition",1,0,xboxGrassTransitionPasses},{"GrassTransitionNoNormalmap",1,0,xboxGrassTransitionNoNormalmapPasses}};
const UniformBinding waterVFields[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0u},
    {"WorldView",0u,16u,ScalarKind::Float,0u},
    {"WorldView",1u,20u,ScalarKind::Float,0u},
    {"WorldView",2u,24u,ScalarKind::Float,0u},
    {"WorldView",3u,28u,ScalarKind::Float,0u},
    {"WorldView",4u,17u,ScalarKind::Float,0u},
    {"WorldView",5u,21u,ScalarKind::Float,0u},
    {"WorldView",6u,25u,ScalarKind::Float,0u},
    {"WorldView",7u,29u,ScalarKind::Float,0u},
    {"WorldView",8u,18u,ScalarKind::Float,0u},
    {"WorldView",9u,22u,ScalarKind::Float,0u},
    {"WorldView",10u,26u,ScalarKind::Float,0u},
    {"WorldView",11u,30u,ScalarKind::Float,0u},
    {"WorldView",12u,19u,ScalarKind::Float,0u},
    {"WorldView",13u,23u,ScalarKind::Float,0u},
    {"WorldView",14u,27u,ScalarKind::Float,0u},
    {"WorldView",15u,31u,ScalarKind::Float,0u},
    {"LocalEyePos",0u,32u,ScalarKind::Float,0u},
    {"LocalEyePos",1u,33u,ScalarKind::Float,0u},
    {"LocalEyePos",2u,34u,ScalarKind::Float,0u},
    {"LocalEyePos",3u,35u,ScalarKind::Float,0u},
    {"LightDirVec",0u,36u,ScalarKind::Float,0u},
    {"LightDirVec",1u,37u,ScalarKind::Float,0u},
    {"LightDirVec",2u,38u,ScalarKind::Float,0u},
    {"Fog_Br_Plus_Bm",0u,40u,ScalarKind::Float,0u},
    {"Fog_Br_Plus_Bm",1u,41u,ScalarKind::Float,0u},
    {"Fog_Br_Plus_Bm",2u,42u,ScalarKind::Float,0u},
    {"Fog_One_Over_BrBm",0u,44u,ScalarKind::Float,0u},
    {"Fog_One_Over_BrBm",1u,45u,ScalarKind::Float,0u},
    {"Fog_One_Over_BrBm",2u,46u,ScalarKind::Float,0u},
    {"Fog_Const_1",0u,48u,ScalarKind::Float,0u},
    {"Fog_Const_1",1u,49u,ScalarKind::Float,0u},
    {"Fog_Const_1",2u,50u,ScalarKind::Float,0u},
    {"Fog_Const_2",0u,52u,ScalarKind::Float,0u},
    {"Fog_Const_2",1u,53u,ScalarKind::Float,0u},
    {"Fog_Const_2",2u,54u,ScalarKind::Float,0u},
    {"Fog_Const_3",0u,56u,ScalarKind::Float,0u},
    {"Fog_Const_3",1u,57u,ScalarKind::Float,0u},
    {"Fog_Const_3",2u,58u,ScalarKind::Float,0u},
    {"Fog_Const_3",3u,59u,ScalarKind::Float,0u},
    {"Fog_DistanceScale",0u,60u,ScalarKind::Float,0u},
};
const UniformBinding waterFFields[] = {
    {"LocalEyePos",0u,0u,ScalarKind::Float,0u},
    {"LocalEyePos",1u,1u,ScalarKind::Float,0u},
    {"LocalEyePos",2u,2u,ScalarKind::Float,0u},
    {"LocalEyePos",3u,3u,ScalarKind::Float,0u},
    {"LightDirVec",0u,4u,ScalarKind::Float,0u},
    {"LightDirVec",1u,5u,ScalarKind::Float,0u},
    {"LightDirVec",2u,6u,ScalarKind::Float,0u},
    {"vTextureOffset",0u,8u,ScalarKind::Float,0u},
    {"vTextureOffset",1u,9u,ScalarKind::Float,0u},
    {"vTextureOffset",2u,10u,ScalarKind::Float,0u},
    {"vTextureOffset",3u,11u,ScalarKind::Float,0u},
    {"SpecularScale",0u,12u,ScalarKind::Float,0u},
};
const VertexInput xboxWaterInputs[]={{0u,0u,0u,false},{5u,0u,3u,false}};
const TextureBinding xboxWaterTextures[]={{16u,"XboxWaterDiffuseSampler",true},{17u,"XboxWaterWaveSampler",true},{18u,"XboxWaterReflectionSampler",true}};
const SamplerPropertyBinding xboxWaterReflectionSampler[]={{gpu::SamplerProperty::AddressU,{"",0u,2u,ScalarKind::Integer}},{gpu::SamplerProperty::AddressV,{"",0u,2u,ScalarKind::Integer}},{gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,0u,ScalarKind::Integer}},{gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,0u,ScalarKind::Integer}},{gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,0u,ScalarKind::Integer}}};
const ParameterDesc xboxWaterParameters[] = {
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,{},"",{}},
    {"WorldView","WORLDVIEW",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,{},"",{}},
    {"LocalEyePos","LOCALEYEPOS",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"LightDirVec","LOCALLIGHTDIRVEC",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,{},"",{}},
    {"Fog_Br_Plus_Bm","FOG_BR_PLUS_BM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,{},"",{}},
    {"Fog_One_Over_BrBm","FOG_ONE_OVER_BRBM",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,{},"",{}},
    {"Fog_Const_1","FOG_CONST_1",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,{},"",{}},
    {"Fog_Const_2","FOG_CONST_2",ParameterKind::Vector,ScalarKind::Float,1u,3u,0u,false,{},"",{}},
    {"Fog_Const_3","FOG_CONST_3",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"Fog_DistanceScale","FOG_DISTANCE_SCALE",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"vTextureOffset","TEXTUREOFFSET",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"SpecularScale","SPECULARPOWER",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"BlendState","BLENDSTATE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,5u,false,{},"",{}},
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressU","BASEADDRESSU",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressV","BASEADDRESSV",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"WaterDiffuseTexture","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"XboxWaterDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"WaterDiffuseTexture",xboxNormalSampler},
    {"WaterWaveTexture","WAVENORMALMAPTEX",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"XboxWaterWaveSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"WaterWaveTexture",xboxNormalSampler},
    {"WaterReflectionTexture","REFLECTEDTEX",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},
    {"XboxWaterReflectionSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"WaterReflectionTexture",xboxWaterReflectionSampler},

};
const PassDesc xboxWaterPasses[]={{"p0",176u,177u,xboxWorldSurfacePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
const TechniqueDesc xboxWaterTechniques[]={{"watersea",1,1,xboxWaterPasses}};
const UniformBinding standardVFields[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0u},
    {"TextureOffset",0u,16u,ScalarKind::Float,0u},
    {"TextureOffset",1u,17u,ScalarKind::Float,0u},
    {"TextureOffset",2u,18u,ScalarKind::Float,0u},
    {"TextureOffset",3u,19u,ScalarKind::Float,0u},
    {"DiffuseColour",0u,20u,ScalarKind::Float,0u},
    {"DiffuseColour",1u,21u,ScalarKind::Float,0u},
    {"DiffuseColour",2u,22u,ScalarKind::Float,0u},
    {"DiffuseColour",3u,23u,ScalarKind::Float,0u},
};
const UniformBinding standardFFields[] = {
    {"DiffuseColour",0u,0u,ScalarKind::Float,0u},
    {"DiffuseColour",1u,1u,ScalarKind::Float,0u},
    {"DiffuseColour",2u,2u,ScalarKind::Float,0u},
    {"DiffuseColour",3u,3u,ScalarKind::Float,0u},
    {"Brightness",0u,4u,ScalarKind::Float,0u},
};
const VertexInput xboxStandardInputs[]={{0u,0u,0u,false},{10u,0u,2u,false},{5u,0u,3u,false},{5u,1u,4u,false}};
const VertexInput xboxWorldPrelitInputs[]={{0u,0u,0u,false},{10u,0u,2u,false},{5u,0u,3u,false}};
const TextureBinding xboxWorldPrelitTextures[]={{16u,"XboxDiffuseSampler",true}};
const TextureBinding xboxStandardTextures[]={{16u,"XboxDiffuseSampler",true},{17u,"XboxStandardMaskSampler",true}};
const PipelineBinding xboxStandardPipeline[]={
    {gpu::PipelineProperty::FogEnabled,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0u,ScalarKind::Integer}},
{gpu::PipelineProperty::Cull,{"",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::ColourMask,{"FEColorWriteFlag",0u,0u,ScalarKind::Integer}}};
const PassDesc xboxStandardPasses[]={{"p0",178u,179u,xboxStandardPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
// Source FE setup binds BASEPOLY to worldprelit; its stock alpha is uniformly
// one. This owner has only UV0 in the original 24-byte declaration, so fold
// the constant mask contribution rather than inventing a missing UV1 input.
const PassDesc xboxWorldPrelitPasses[]={{"p0",207u,208u,xboxStandardPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
const UniformBinding boneVFields[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0u},
    {"WorldView",0u,16u,ScalarKind::Float,0u},
    {"WorldView",1u,20u,ScalarKind::Float,0u},
    {"WorldView",2u,24u,ScalarKind::Float,0u},
    {"WorldView",3u,28u,ScalarKind::Float,0u},
    {"WorldView",4u,17u,ScalarKind::Float,0u},
    {"WorldView",5u,21u,ScalarKind::Float,0u},
    {"WorldView",6u,25u,ScalarKind::Float,0u},
    {"WorldView",7u,29u,ScalarKind::Float,0u},
    {"WorldView",8u,18u,ScalarKind::Float,0u},
    {"WorldView",9u,22u,ScalarKind::Float,0u},
    {"WorldView",10u,26u,ScalarKind::Float,0u},
    {"WorldView",11u,30u,ScalarKind::Float,0u},
    {"WorldView",12u,19u,ScalarKind::Float,0u},
    {"WorldView",13u,23u,ScalarKind::Float,0u},
    {"WorldView",14u,27u,ScalarKind::Float,0u},
    {"WorldView",15u,31u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",0u,32u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",1u,36u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",2u,40u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",3u,44u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",4u,33u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",5u,37u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",6u,41u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",7u,45u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",8u,34u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",9u,38u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",10u,42u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",11u,46u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",12u,35u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",13u,39u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",14u,43u,ScalarKind::Float,0u},
    {"LocalDirectionMatrix",15u,47u,ScalarKind::Float,0u},
    {"LocalColourMatrix",0u,48u,ScalarKind::Float,0u},
    {"LocalColourMatrix",1u,52u,ScalarKind::Float,0u},
    {"LocalColourMatrix",2u,56u,ScalarKind::Float,0u},
    {"LocalColourMatrix",3u,60u,ScalarKind::Float,0u},
    {"LocalColourMatrix",4u,49u,ScalarKind::Float,0u},
    {"LocalColourMatrix",5u,53u,ScalarKind::Float,0u},
    {"LocalColourMatrix",6u,57u,ScalarKind::Float,0u},
    {"LocalColourMatrix",7u,61u,ScalarKind::Float,0u},
    {"LocalColourMatrix",8u,50u,ScalarKind::Float,0u},
    {"LocalColourMatrix",9u,54u,ScalarKind::Float,0u},
    {"LocalColourMatrix",10u,58u,ScalarKind::Float,0u},
    {"LocalColourMatrix",11u,62u,ScalarKind::Float,0u},
    {"LocalColourMatrix",12u,51u,ScalarKind::Float,0u},
    {"LocalColourMatrix",13u,55u,ScalarKind::Float,0u},
    {"LocalColourMatrix",14u,59u,ScalarKind::Float,0u},
    {"LocalColourMatrix",15u,63u,ScalarKind::Float,0u},
    {"BlendMatrices",0u,64u,ScalarKind::Float,0u},
    {"BlendMatrices",1u,68u,ScalarKind::Float,0u},
    {"BlendMatrices",2u,72u,ScalarKind::Float,0u},
    {"BlendMatrices",3u,76u,ScalarKind::Float,0u},
    {"BlendMatrices",4u,65u,ScalarKind::Float,0u},
    {"BlendMatrices",5u,69u,ScalarKind::Float,0u},
    {"BlendMatrices",6u,73u,ScalarKind::Float,0u},
    {"BlendMatrices",7u,77u,ScalarKind::Float,0u},
    {"BlendMatrices",8u,66u,ScalarKind::Float,0u},
    {"BlendMatrices",9u,70u,ScalarKind::Float,0u},
    {"BlendMatrices",10u,74u,ScalarKind::Float,0u},
    {"BlendMatrices",11u,78u,ScalarKind::Float,0u},
    {"BlendMatrices",12u,67u,ScalarKind::Float,0u},
    {"BlendMatrices",13u,71u,ScalarKind::Float,0u},
    {"BlendMatrices",14u,75u,ScalarKind::Float,0u},
    {"BlendMatrices",15u,79u,ScalarKind::Float,0u},
    {"BlendMatrices",16u,80u,ScalarKind::Float,0u},
    {"BlendMatrices",17u,84u,ScalarKind::Float,0u},
    {"BlendMatrices",18u,88u,ScalarKind::Float,0u},
    {"BlendMatrices",19u,92u,ScalarKind::Float,0u},
    {"BlendMatrices",20u,81u,ScalarKind::Float,0u},
    {"BlendMatrices",21u,85u,ScalarKind::Float,0u},
    {"BlendMatrices",22u,89u,ScalarKind::Float,0u},
    {"BlendMatrices",23u,93u,ScalarKind::Float,0u},
    {"BlendMatrices",24u,82u,ScalarKind::Float,0u},
    {"BlendMatrices",25u,86u,ScalarKind::Float,0u},
    {"BlendMatrices",26u,90u,ScalarKind::Float,0u},
    {"BlendMatrices",27u,94u,ScalarKind::Float,0u},
    {"BlendMatrices",28u,83u,ScalarKind::Float,0u},
    {"BlendMatrices",29u,87u,ScalarKind::Float,0u},
    {"BlendMatrices",30u,91u,ScalarKind::Float,0u},
    {"BlendMatrices",31u,95u,ScalarKind::Float,0u},
    {"BlendMatrices",32u,96u,ScalarKind::Float,0u},
    {"BlendMatrices",33u,100u,ScalarKind::Float,0u},
    {"BlendMatrices",34u,104u,ScalarKind::Float,0u},
    {"BlendMatrices",35u,108u,ScalarKind::Float,0u},
    {"BlendMatrices",36u,97u,ScalarKind::Float,0u},
    {"BlendMatrices",37u,101u,ScalarKind::Float,0u},
    {"BlendMatrices",38u,105u,ScalarKind::Float,0u},
    {"BlendMatrices",39u,109u,ScalarKind::Float,0u},
    {"BlendMatrices",40u,98u,ScalarKind::Float,0u},
    {"BlendMatrices",41u,102u,ScalarKind::Float,0u},
    {"BlendMatrices",42u,106u,ScalarKind::Float,0u},
    {"BlendMatrices",43u,110u,ScalarKind::Float,0u},
    {"BlendMatrices",44u,99u,ScalarKind::Float,0u},
    {"BlendMatrices",45u,103u,ScalarKind::Float,0u},
    {"BlendMatrices",46u,107u,ScalarKind::Float,0u},
    {"BlendMatrices",47u,111u,ScalarKind::Float,0u},
    {"BlendMatrices",48u,112u,ScalarKind::Float,0u},
    {"BlendMatrices",49u,116u,ScalarKind::Float,0u},
    {"BlendMatrices",50u,120u,ScalarKind::Float,0u},
    {"BlendMatrices",51u,124u,ScalarKind::Float,0u},
    {"BlendMatrices",52u,113u,ScalarKind::Float,0u},
    {"BlendMatrices",53u,117u,ScalarKind::Float,0u},
    {"BlendMatrices",54u,121u,ScalarKind::Float,0u},
    {"BlendMatrices",55u,125u,ScalarKind::Float,0u},
    {"BlendMatrices",56u,114u,ScalarKind::Float,0u},
    {"BlendMatrices",57u,118u,ScalarKind::Float,0u},
    {"BlendMatrices",58u,122u,ScalarKind::Float,0u},
    {"BlendMatrices",59u,126u,ScalarKind::Float,0u},
    {"BlendMatrices",60u,115u,ScalarKind::Float,0u},
    {"BlendMatrices",61u,119u,ScalarKind::Float,0u},
    {"BlendMatrices",62u,123u,ScalarKind::Float,0u},
    {"BlendMatrices",63u,127u,ScalarKind::Float,0u},
    {"BlendMatrices",64u,128u,ScalarKind::Float,0u},
    {"BlendMatrices",65u,132u,ScalarKind::Float,0u},
    {"BlendMatrices",66u,136u,ScalarKind::Float,0u},
    {"BlendMatrices",67u,140u,ScalarKind::Float,0u},
    {"BlendMatrices",68u,129u,ScalarKind::Float,0u},
    {"BlendMatrices",69u,133u,ScalarKind::Float,0u},
    {"BlendMatrices",70u,137u,ScalarKind::Float,0u},
    {"BlendMatrices",71u,141u,ScalarKind::Float,0u},
    {"BlendMatrices",72u,130u,ScalarKind::Float,0u},
    {"BlendMatrices",73u,134u,ScalarKind::Float,0u},
    {"BlendMatrices",74u,138u,ScalarKind::Float,0u},
    {"BlendMatrices",75u,142u,ScalarKind::Float,0u},
    {"BlendMatrices",76u,131u,ScalarKind::Float,0u},
    {"BlendMatrices",77u,135u,ScalarKind::Float,0u},
    {"BlendMatrices",78u,139u,ScalarKind::Float,0u},
    {"BlendMatrices",79u,143u,ScalarKind::Float,0u},
    {"BlendMatrices",80u,144u,ScalarKind::Float,0u},
    {"BlendMatrices",81u,148u,ScalarKind::Float,0u},
    {"BlendMatrices",82u,152u,ScalarKind::Float,0u},
    {"BlendMatrices",83u,156u,ScalarKind::Float,0u},
    {"BlendMatrices",84u,145u,ScalarKind::Float,0u},
    {"BlendMatrices",85u,149u,ScalarKind::Float,0u},
    {"BlendMatrices",86u,153u,ScalarKind::Float,0u},
    {"BlendMatrices",87u,157u,ScalarKind::Float,0u},
    {"BlendMatrices",88u,146u,ScalarKind::Float,0u},
    {"BlendMatrices",89u,150u,ScalarKind::Float,0u},
    {"BlendMatrices",90u,154u,ScalarKind::Float,0u},
    {"BlendMatrices",91u,158u,ScalarKind::Float,0u},
    {"BlendMatrices",92u,147u,ScalarKind::Float,0u},
    {"BlendMatrices",93u,151u,ScalarKind::Float,0u},
    {"BlendMatrices",94u,155u,ScalarKind::Float,0u},
    {"BlendMatrices",95u,159u,ScalarKind::Float,0u},
    {"BlendMatrices",96u,160u,ScalarKind::Float,0u},
    {"BlendMatrices",97u,164u,ScalarKind::Float,0u},
    {"BlendMatrices",98u,168u,ScalarKind::Float,0u},
    {"BlendMatrices",99u,172u,ScalarKind::Float,0u},
    {"BlendMatrices",100u,161u,ScalarKind::Float,0u},
    {"BlendMatrices",101u,165u,ScalarKind::Float,0u},
    {"BlendMatrices",102u,169u,ScalarKind::Float,0u},
    {"BlendMatrices",103u,173u,ScalarKind::Float,0u},
    {"BlendMatrices",104u,162u,ScalarKind::Float,0u},
    {"BlendMatrices",105u,166u,ScalarKind::Float,0u},
    {"BlendMatrices",106u,170u,ScalarKind::Float,0u},
    {"BlendMatrices",107u,174u,ScalarKind::Float,0u},
    {"BlendMatrices",108u,163u,ScalarKind::Float,0u},
    {"BlendMatrices",109u,167u,ScalarKind::Float,0u},
    {"BlendMatrices",110u,171u,ScalarKind::Float,0u},
    {"BlendMatrices",111u,175u,ScalarKind::Float,0u},
    {"BlendMatrices",112u,176u,ScalarKind::Float,0u},
    {"BlendMatrices",113u,180u,ScalarKind::Float,0u},
    {"BlendMatrices",114u,184u,ScalarKind::Float,0u},
    {"BlendMatrices",115u,188u,ScalarKind::Float,0u},
    {"BlendMatrices",116u,177u,ScalarKind::Float,0u},
    {"BlendMatrices",117u,181u,ScalarKind::Float,0u},
    {"BlendMatrices",118u,185u,ScalarKind::Float,0u},
    {"BlendMatrices",119u,189u,ScalarKind::Float,0u},
    {"BlendMatrices",120u,178u,ScalarKind::Float,0u},
    {"BlendMatrices",121u,182u,ScalarKind::Float,0u},
    {"BlendMatrices",122u,186u,ScalarKind::Float,0u},
    {"BlendMatrices",123u,190u,ScalarKind::Float,0u},
    {"BlendMatrices",124u,179u,ScalarKind::Float,0u},
    {"BlendMatrices",125u,183u,ScalarKind::Float,0u},
    {"BlendMatrices",126u,187u,ScalarKind::Float,0u},
    {"BlendMatrices",127u,191u,ScalarKind::Float,0u},
    {"BlendMatrices",128u,192u,ScalarKind::Float,0u},
    {"BlendMatrices",129u,196u,ScalarKind::Float,0u},
    {"BlendMatrices",130u,200u,ScalarKind::Float,0u},
    {"BlendMatrices",131u,204u,ScalarKind::Float,0u},
    {"BlendMatrices",132u,193u,ScalarKind::Float,0u},
    {"BlendMatrices",133u,197u,ScalarKind::Float,0u},
    {"BlendMatrices",134u,201u,ScalarKind::Float,0u},
    {"BlendMatrices",135u,205u,ScalarKind::Float,0u},
    {"BlendMatrices",136u,194u,ScalarKind::Float,0u},
    {"BlendMatrices",137u,198u,ScalarKind::Float,0u},
    {"BlendMatrices",138u,202u,ScalarKind::Float,0u},
    {"BlendMatrices",139u,206u,ScalarKind::Float,0u},
    {"BlendMatrices",140u,195u,ScalarKind::Float,0u},
    {"BlendMatrices",141u,199u,ScalarKind::Float,0u},
    {"BlendMatrices",142u,203u,ScalarKind::Float,0u},
    {"BlendMatrices",143u,207u,ScalarKind::Float,0u},
    {"BlendMatrices",144u,208u,ScalarKind::Float,0u},
    {"BlendMatrices",145u,212u,ScalarKind::Float,0u},
    {"BlendMatrices",146u,216u,ScalarKind::Float,0u},
    {"BlendMatrices",147u,220u,ScalarKind::Float,0u},
    {"BlendMatrices",148u,209u,ScalarKind::Float,0u},
    {"BlendMatrices",149u,213u,ScalarKind::Float,0u},
    {"BlendMatrices",150u,217u,ScalarKind::Float,0u},
    {"BlendMatrices",151u,221u,ScalarKind::Float,0u},
    {"BlendMatrices",152u,210u,ScalarKind::Float,0u},
    {"BlendMatrices",153u,214u,ScalarKind::Float,0u},
    {"BlendMatrices",154u,218u,ScalarKind::Float,0u},
    {"BlendMatrices",155u,222u,ScalarKind::Float,0u},
    {"BlendMatrices",156u,211u,ScalarKind::Float,0u},
    {"BlendMatrices",157u,215u,ScalarKind::Float,0u},
    {"BlendMatrices",158u,219u,ScalarKind::Float,0u},
    {"BlendMatrices",159u,223u,ScalarKind::Float,0u},
    {"BlendMatrices",160u,224u,ScalarKind::Float,0u},
    {"BlendMatrices",161u,228u,ScalarKind::Float,0u},
    {"BlendMatrices",162u,232u,ScalarKind::Float,0u},
    {"BlendMatrices",163u,236u,ScalarKind::Float,0u},
    {"BlendMatrices",164u,225u,ScalarKind::Float,0u},
    {"BlendMatrices",165u,229u,ScalarKind::Float,0u},
    {"BlendMatrices",166u,233u,ScalarKind::Float,0u},
    {"BlendMatrices",167u,237u,ScalarKind::Float,0u},
    {"BlendMatrices",168u,226u,ScalarKind::Float,0u},
    {"BlendMatrices",169u,230u,ScalarKind::Float,0u},
    {"BlendMatrices",170u,234u,ScalarKind::Float,0u},
    {"BlendMatrices",171u,238u,ScalarKind::Float,0u},
    {"BlendMatrices",172u,227u,ScalarKind::Float,0u},
    {"BlendMatrices",173u,231u,ScalarKind::Float,0u},
    {"BlendMatrices",174u,235u,ScalarKind::Float,0u},
    {"BlendMatrices",175u,239u,ScalarKind::Float,0u},
    {"BlendMatrices",176u,240u,ScalarKind::Float,0u},
    {"BlendMatrices",177u,244u,ScalarKind::Float,0u},
    {"BlendMatrices",178u,248u,ScalarKind::Float,0u},
    {"BlendMatrices",179u,252u,ScalarKind::Float,0u},
    {"BlendMatrices",180u,241u,ScalarKind::Float,0u},
    {"BlendMatrices",181u,245u,ScalarKind::Float,0u},
    {"BlendMatrices",182u,249u,ScalarKind::Float,0u},
    {"BlendMatrices",183u,253u,ScalarKind::Float,0u},
    {"BlendMatrices",184u,242u,ScalarKind::Float,0u},
    {"BlendMatrices",185u,246u,ScalarKind::Float,0u},
    {"BlendMatrices",186u,250u,ScalarKind::Float,0u},
    {"BlendMatrices",187u,254u,ScalarKind::Float,0u},
    {"BlendMatrices",188u,243u,ScalarKind::Float,0u},
    {"BlendMatrices",189u,247u,ScalarKind::Float,0u},
    {"BlendMatrices",190u,251u,ScalarKind::Float,0u},
    {"BlendMatrices",191u,255u,ScalarKind::Float,0u},
    {"BlendMatrices",192u,256u,ScalarKind::Float,0u},
    {"BlendMatrices",193u,260u,ScalarKind::Float,0u},
    {"BlendMatrices",194u,264u,ScalarKind::Float,0u},
    {"BlendMatrices",195u,268u,ScalarKind::Float,0u},
    {"BlendMatrices",196u,257u,ScalarKind::Float,0u},
    {"BlendMatrices",197u,261u,ScalarKind::Float,0u},
    {"BlendMatrices",198u,265u,ScalarKind::Float,0u},
    {"BlendMatrices",199u,269u,ScalarKind::Float,0u},
    {"BlendMatrices",200u,258u,ScalarKind::Float,0u},
    {"BlendMatrices",201u,262u,ScalarKind::Float,0u},
    {"BlendMatrices",202u,266u,ScalarKind::Float,0u},
    {"BlendMatrices",203u,270u,ScalarKind::Float,0u},
    {"BlendMatrices",204u,259u,ScalarKind::Float,0u},
    {"BlendMatrices",205u,263u,ScalarKind::Float,0u},
    {"BlendMatrices",206u,267u,ScalarKind::Float,0u},
    {"BlendMatrices",207u,271u,ScalarKind::Float,0u},
    {"BlendMatrices",208u,272u,ScalarKind::Float,0u},
    {"BlendMatrices",209u,276u,ScalarKind::Float,0u},
    {"BlendMatrices",210u,280u,ScalarKind::Float,0u},
    {"BlendMatrices",211u,284u,ScalarKind::Float,0u},
    {"BlendMatrices",212u,273u,ScalarKind::Float,0u},
    {"BlendMatrices",213u,277u,ScalarKind::Float,0u},
    {"BlendMatrices",214u,281u,ScalarKind::Float,0u},
    {"BlendMatrices",215u,285u,ScalarKind::Float,0u},
    {"BlendMatrices",216u,274u,ScalarKind::Float,0u},
    {"BlendMatrices",217u,278u,ScalarKind::Float,0u},
    {"BlendMatrices",218u,282u,ScalarKind::Float,0u},
    {"BlendMatrices",219u,286u,ScalarKind::Float,0u},
    {"BlendMatrices",220u,275u,ScalarKind::Float,0u},
    {"BlendMatrices",221u,279u,ScalarKind::Float,0u},
    {"BlendMatrices",222u,283u,ScalarKind::Float,0u},
    {"BlendMatrices",223u,287u,ScalarKind::Float,0u},
    {"BlendMatrices",224u,288u,ScalarKind::Float,0u},
    {"BlendMatrices",225u,292u,ScalarKind::Float,0u},
    {"BlendMatrices",226u,296u,ScalarKind::Float,0u},
    {"BlendMatrices",227u,300u,ScalarKind::Float,0u},
    {"BlendMatrices",228u,289u,ScalarKind::Float,0u},
    {"BlendMatrices",229u,293u,ScalarKind::Float,0u},
    {"BlendMatrices",230u,297u,ScalarKind::Float,0u},
    {"BlendMatrices",231u,301u,ScalarKind::Float,0u},
    {"BlendMatrices",232u,290u,ScalarKind::Float,0u},
    {"BlendMatrices",233u,294u,ScalarKind::Float,0u},
    {"BlendMatrices",234u,298u,ScalarKind::Float,0u},
    {"BlendMatrices",235u,302u,ScalarKind::Float,0u},
    {"BlendMatrices",236u,291u,ScalarKind::Float,0u},
    {"BlendMatrices",237u,295u,ScalarKind::Float,0u},
    {"BlendMatrices",238u,299u,ScalarKind::Float,0u},
    {"BlendMatrices",239u,303u,ScalarKind::Float,0u},
    {"BlendMatrices",240u,304u,ScalarKind::Float,0u},
    {"BlendMatrices",241u,308u,ScalarKind::Float,0u},
    {"BlendMatrices",242u,312u,ScalarKind::Float,0u},
    {"BlendMatrices",243u,316u,ScalarKind::Float,0u},
    {"BlendMatrices",244u,305u,ScalarKind::Float,0u},
    {"BlendMatrices",245u,309u,ScalarKind::Float,0u},
    {"BlendMatrices",246u,313u,ScalarKind::Float,0u},
    {"BlendMatrices",247u,317u,ScalarKind::Float,0u},
    {"BlendMatrices",248u,306u,ScalarKind::Float,0u},
    {"BlendMatrices",249u,310u,ScalarKind::Float,0u},
    {"BlendMatrices",250u,314u,ScalarKind::Float,0u},
    {"BlendMatrices",251u,318u,ScalarKind::Float,0u},
    {"BlendMatrices",252u,307u,ScalarKind::Float,0u},
    {"BlendMatrices",253u,311u,ScalarKind::Float,0u},
    {"BlendMatrices",254u,315u,ScalarKind::Float,0u},
    {"BlendMatrices",255u,319u,ScalarKind::Float,0u},
    {"LocalEyePos",0u,320u,ScalarKind::Float,0u},
    {"LocalEyePos",1u,321u,ScalarKind::Float,0u},
    {"LocalEyePos",2u,322u,ScalarKind::Float,0u},
    {"LocalEyePos",3u,323u,ScalarKind::Float,0u},
    {"DiffuseMin",0u,324u,ScalarKind::Float,0u},
    {"DiffuseMin",1u,325u,ScalarKind::Float,0u},
    {"DiffuseMin",2u,326u,ScalarKind::Float,0u},
    {"DiffuseMin",3u,327u,ScalarKind::Float,0u},
    {"DiffuseRange",0u,328u,ScalarKind::Float,0u},
    {"DiffuseRange",1u,329u,ScalarKind::Float,0u},
    {"DiffuseRange",2u,330u,ScalarKind::Float,0u},
    {"DiffuseRange",3u,331u,ScalarKind::Float,0u},
    {"SpecularMin",0u,332u,ScalarKind::Float,0u},
    {"SpecularMin",1u,333u,ScalarKind::Float,0u},
    {"SpecularMin",2u,334u,ScalarKind::Float,0u},
    {"SpecularMin",3u,335u,ScalarKind::Float,0u},
    {"SpecularRange",0u,336u,ScalarKind::Float,0u},
    {"SpecularRange",1u,337u,ScalarKind::Float,0u},
    {"SpecularRange",2u,338u,ScalarKind::Float,0u},
    {"SpecularRange",3u,339u,ScalarKind::Float,0u},
    {"EnvmapMin",0u,340u,ScalarKind::Float,0u},
    {"EnvmapMin",1u,341u,ScalarKind::Float,0u},
    {"EnvmapMin",2u,342u,ScalarKind::Float,0u},
    {"EnvmapMin",3u,343u,ScalarKind::Float,0u},
    {"EnvmapRange",0u,344u,ScalarKind::Float,0u},
    {"EnvmapRange",1u,345u,ScalarKind::Float,0u},
    {"EnvmapRange",2u,346u,ScalarKind::Float,0u},
    {"EnvmapRange",3u,347u,ScalarKind::Float,0u},
    {"SpecularPower",0u,348u,ScalarKind::Float,0u},
    {"EnvmapPower",0u,352u,ScalarKind::Float,0u},
};
const UniformBinding boneFFields[] = {
    {"Brightness",0u,0u,ScalarKind::Float,0u},
    {"SpecMapScale",0u,4u,ScalarKind::Float,0u},
};
const VertexInput xboxBoneInputs[]={{0u,0u,0u,false},{3u,0u,1u,false},{5u,0u,3u,false},{1u,0u,4u,false},{2u,0u,5u,false}};
const TextureBinding xboxBoneTextures[]={{16u,"XboxDiffuseSampler",true},{17u,"XboxBoneEnvironmentSampler",true},{18u,"XboxSpecularSampler",true}};
const PipelineBinding xboxBonePipeline[]={
    {gpu::PipelineProperty::FogEnabled,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0u,ScalarKind::Integer}},
{gpu::PipelineProperty::DepthWrite,{"",0u,1u,ScalarKind::Integer}}};
const PassDesc xboxBonePasses[]={{"p0",180u,181u,xboxBonePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
const UniformBinding depthVFields[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0u},
};
const UniformBinding depthFFields[] = {
    {"ShadowAlphaEnabled",0u,0u,ScalarKind::Integer,0u},
    {"ShadowAlphaMin",0u,4u,ScalarKind::Float,0u},
    {"DiffuseMapWidth",0u,8u,ScalarKind::Float,0u},
    {"DiffuseMapHeight",0u,12u,ScalarKind::Float,0u},
};
const VertexInput xboxPositionInputs[]={{0u,0u,0u,false}};
const VertexInput xboxPositionColourInputs[]={{0u,0u,0u,false},{10u,0u,2u,false}};
const VertexInput xboxPositionUvInputs[]={{0u,0u,0u,false},{5u,0u,3u,false}};
const TextureBinding xboxDepthAlphaTextures[]={{16u,"XboxDiffuseSampler",true}};
const PipelineBinding xboxZPipeline[]={{gpu::PipelineProperty::ColourMask,{"",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::AlphaTest,{"",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0u,ScalarKind::Integer}}};
const PipelineBinding xboxLightPipeline[]={{gpu::PipelineProperty::ColourMask,{"",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::Cull,{"",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::ClipPlanes,{"",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::DepthClamp,{"",0u,1u,ScalarKind::Integer}}};
const PipelineBinding xboxLightAlphaPipeline[]={{gpu::PipelineProperty::Cull,{"",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::ClipPlanes,{"",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::DepthClamp,{"",0u,1u,ScalarKind::Integer}},{gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0u,ScalarKind::Integer}}};
const PipelineBinding xboxWhitePipeline[]={{gpu::PipelineProperty::Cull,{"",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0u,ScalarKind::Integer}}};
const PassDesc xboxZPrePassPasses[]={
    {"p0",182u,183u,xboxZPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxRenderVertexColourPasses[]={
    {"p0",184u,185u,{},{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxRenderLightPasses[]={
    {"p0",186u,183u,xboxLightPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxRenderLightAlphaTexPasses[]={
    {"p0",186u,188u,xboxLightAlphaPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxRenderWhitePasses[]={
    {"p0",182u,187u,xboxWhitePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxRenderWhiteAlphaTexPasses[]={
    {"p0",186u,189u,xboxWhitePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxRenderTexelDensityPasses[]={
    {"p0",186u,190u,xboxWhitePipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const TechniqueDesc xboxSharedTechniques[]={{"ZPrePass",1,0,xboxZPrePassPasses},{"RenderVertexColour",1,0,xboxRenderVertexColourPasses},{"RenderLight",1,0,xboxRenderLightPasses},{"RenderLightAlphaTex",1,0,xboxRenderLightAlphaTexPasses},{"RenderWhite",1,0,xboxRenderWhitePasses},{"RenderWhiteAlphaTex",1,0,xboxRenderWhiteAlphaTexPasses},{"RenderTexelDensity",1,0,xboxRenderTexelDensityPasses}};
const ParameterDesc xboxSharedParameters[] = {
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,{},"",{}},
    {"ShadowAlphaEnabled","SHADOWMAP_ALPHA_ENABLED",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ShadowAlphaMin","SHADOWMAP_ALPHAMIN",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"DiffuseMapWidth","DIFFUSEMAP_WIDTH",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"DiffuseMapHeight","DIFFUSEMAP_HEIGHT",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"Cull_Mode","CULL_MODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressU","BASEADDRESSU",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseAddressV","BASEADDRESSV",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseMinTextureFilter","BASEMINTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseMagTextureFilter","BASEMAGTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"BaseMipTextureFilter","BASEMIPTEXTUREFILTER",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
{"SharedDiffuseTexture","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},{"XboxDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"SharedDiffuseTexture",xboxNormalSampler},
};
// Source global.h/shadowmap_fx_def.h fields needed by the light-space phase.
// No initial alpha/dimension values are invented: the phase publisher supplies them.
const ParameterDesc xboxExclusiveAlphaFields[] = {
    {"ShadowAlphaEnabled","SHADOWMAP_ALPHA_ENABLED",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,false,{},"",{}},
    {"ShadowAlphaMin","SHADOWMAP_ALPHAMIN",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"DiffuseMapWidth","DIFFUSEMAP_WIDTH",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"DiffuseMapHeight","DIFFUSEMAP_HEIGHT",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
};
const ParameterDesc xboxGrassDepthFields[] = {
    xboxExclusiveAlphaFields[0],xboxExclusiveAlphaFields[1],
    xboxExclusiveAlphaFields[2],xboxExclusiveAlphaFields[3],
    {"ColorWriteMode","COLORWRITEMODE",ParameterKind::Scalar,ScalarKind::Integer,1u,1u,0u,true,{},"",{}},
    // Both authored grass passes sample the same shared DiffuseMap texture.
    // Alias only the sampler name; retain one unique texture semantic/cell.
    {"XboxDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"GrassDiffuseTexture",xboxNormalSampler},
};
template<std::size_t Base,std::size_t Extra>
auto AppendPhaseParameters(const ParameterDesc (&base)[Base],const ParameterDesc (&extra)[Extra]) {
    std::array<ParameterDesc,Base+Extra> result{};
    for(std::size_t i=0;i<Base;++i) result[i]=base[i];
    for(std::size_t i=0;i<Extra;++i) result[Base+i]=extra[i];
    return result;
}
const auto xboxGrassPhaseParameters=AppendPhaseParameters(xboxGrassParameters,xboxGrassDepthFields);
const auto xboxCarNormalPhaseParameters=AppendPhaseParameters(material0parameters,xboxExclusiveAlphaFields);
// The source trees sampler wraps explicitly; it does not use BaseAddressU/V.
const SamplerPropertyBinding xboxTreeDepthSampler[] = {
    {gpu::SamplerProperty::AddressU,{"",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::AddressV,{"",0u,0u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MinFilter,{"BaseMinTextureFilter",0u,1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MagFilter,{"BaseMagTextureFilter",0u,1u,ScalarKind::Integer}},
    {gpu::SamplerProperty::MipFilter,{"BaseMipTextureFilter",0u,2u,ScalarKind::Integer}},
};
const ParameterDesc xboxTreeDepthFields[] = {
    xboxExclusiveAlphaFields[0],xboxExclusiveAlphaFields[1],
    xboxExclusiveAlphaFields[2],xboxExclusiveAlphaFields[3],
    {"XboxDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"diffusemap",xboxTreeDepthSampler},
};
const auto xboxWindowPhaseParameters=AppendPhaseParameters(material6parameters,xboxExclusiveAlphaFields);
const auto xboxTreePhaseParameters=AppendPhaseParameters(material18parameters,xboxTreeDepthFields);
const auto xboxWorldPhaseParameters=AppendPhaseParameters(material21parameters,xboxExclusiveAlphaFields);
const auto xboxNormalPhaseParameters=AppendPhaseParameters(material26parameters,xboxExclusiveAlphaFields);
const auto xboxReflectPhaseParameters=AppendPhaseParameters(material30parameters,xboxExclusiveAlphaFields);
const std::uint32_t xboxBoneEyeDefaults[]={0u,0u,0u,0u};
const auto xboxBoneParameters=[] {
    auto result=std::to_array(material22parameters);
    // The Xbox compiled shader declares float4 LocalEyePos; retain the PC float3 schema.
    result[9].columns=4u;
    result[9].defaults=xboxBoneEyeDefaults;
    return result;
}();
const UniformBinding debugFFields[] = {
    {"PixelizationScale",0u,0u,ScalarKind::Float,0u},
    {"PixelizationScale",1u,1u,ScalarKind::Float,0u},
};
const TextureBinding xboxDebugDiffuseTextures[]={{16u,"XboxDebugDiffuseSampler",true}};
const TextureBinding xboxDebugOneDTextures[]={{17u,"XboxDebugOneDSampler",true}};
const TextureBinding xboxDebugMiscTextures[]={{18u,"XboxDebugMiscSampler",true}};
const TextureBinding xboxDebugMultiplyTextures[]={{16u,"XboxDebugDiffuseSampler",true},{18u,"XboxDebugMiscSampler",true}};
const PassDesc xboxscreen_poly_rgba_texturePasses[]={
    {"p0",191u,192u,{},{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxscreen_poly_alpha_texturePasses[]={
    {"p0",191u,193u,{},{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxscreen_poly_1d_texturePasses[]={
    {"p0",191u,194u,{},{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxscreen_poly_fp32_texturePasses[]={
    {"p0",191u,195u,{},{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxscreen_poly_multiply_textures_alphaPasses[]={
    {"p0",191u,196u,{},{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxscreen_poly_alphaPasses[]={
    {"p0",191u,197u,{},{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxscreen_poly_doublePasses[]={
    {"p0",191u,198u,{},{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const SamplerPropertyBinding xboxDebugLinearSampler[]={{gpu::SamplerProperty::AddressU,{"",0u,2u,ScalarKind::Integer}},{gpu::SamplerProperty::AddressV,{"",0u,2u,ScalarKind::Integer}},{gpu::SamplerProperty::MinFilter,{"",0u,1u,ScalarKind::Integer}},{gpu::SamplerProperty::MagFilter,{"",0u,1u,ScalarKind::Integer}},{gpu::SamplerProperty::MipFilter,{"",0u,0u,ScalarKind::Integer}}};
const SamplerPropertyBinding xboxDebugNearestSampler[]={{gpu::SamplerProperty::AddressU,{"",0u,2u,ScalarKind::Integer}},{gpu::SamplerProperty::AddressV,{"",0u,2u,ScalarKind::Integer}},{gpu::SamplerProperty::MinFilter,{"",0u,0u,ScalarKind::Integer}},{gpu::SamplerProperty::MagFilter,{"",0u,0u,ScalarKind::Integer}},{gpu::SamplerProperty::MipFilter,{"",0u,1u,ScalarKind::Integer}}};
const ParameterDesc xboxDebugParameters[] = {
    {"PixelizationScale","",ParameterKind::Vector,ScalarKind::Float,1u,2u,0u,false,{},"",{}},
{"DebugDiffuseTexture","DiffuseMap",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},{"XboxDebugDiffuseSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"DebugDiffuseTexture",xboxDebugLinearSampler},
{"DebugOneDTexture","MISCMAP1D",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},{"XboxDebugOneDSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"DebugOneDTexture",xboxDebugLinearSampler},
{"DebugMiscTexture","MISCMAP1",ParameterKind::Texture,ScalarKind::Boolean,0u,0u,0u,false,{},"",{}},{"XboxDebugMiscSampler","",ParameterKind::Sampler,ScalarKind::Boolean,0u,0u,0u,false,{},"DebugMiscTexture",xboxDebugNearestSampler},

};
const TechniqueDesc xboxDebugTechniques[]={{"screen_poly_rgba_texture",1,0,xboxscreen_poly_rgba_texturePasses},{"screen_poly_alpha_texture",1,0,xboxscreen_poly_alpha_texturePasses},{"screen_poly_1d_texture",1,0,xboxscreen_poly_1d_texturePasses},{"screen_poly_fp32_texture",1,0,xboxscreen_poly_fp32_texturePasses},{"screen_poly_multiply_textures_alpha",1,0,xboxscreen_poly_multiply_textures_alphaPasses},{"screen_poly_alpha",1,0,xboxscreen_poly_alphaPasses},{"screen_poly_double",1,0,xboxscreen_poly_doublePasses}};
const UniformBinding volumeVFields[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0u},
    {"LocalLightPos",0u,16u,ScalarKind::Float,0u},
    {"LocalLightPos",1u,17u,ScalarKind::Float,0u},
    {"LocalLightPos",2u,18u,ScalarKind::Float,0u},
    {"LocalLightPos",3u,19u,ScalarKind::Float,0u},
    {"ShadowVolumeOffset",0u,20u,ScalarKind::Float,0u},
};
const UniformBinding meshFFields[] = {
    {"DiffuseColour",0u,0u,ScalarKind::Float,0u},
    {"DiffuseColour",1u,1u,ScalarKind::Float,0u},
    {"DiffuseColour",2u,2u,ScalarKind::Float,0u},
    {"DiffuseColour",3u,3u,ScalarKind::Float,0u},
};
const PassDesc xboxdebugShadowVolumePasses[]={
    {"p0",199u,185u,{},{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxdebugRenderStencilBufferPasses[]={
    {"p0",200u,185u,{},{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PipelineBinding xboxFastDepthPipeline[]={{gpu::PipelineProperty::ColourMask,{"",0u,0u,ScalarKind::Integer}}};
const PassDesc xboxStencilShadowVolumeMultiPassPasses[]={
    {"p0",199u,183u,xboxFastDepthPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
    {"p1",199u,183u,xboxFastDepthPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxStencilShadowVolume2SidedPasses[]={
    {"p0",199u,183u,xboxFastDepthPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxdebugShadowMapMeshPasses[]={
    {"p0",201u,202u,{},{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const PassDesc xboxshadowMapMeshPasses[]={
    {"p0",201u,183u,xboxFastDepthPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const ParameterDesc xboxVolumeParameters[] = {
    {"WorldViewProj","WORLDVIEWPROJECTION",ParameterKind::Matrix,ScalarKind::Float,4u,4u,0u,false,{},"",{}},
    {"LocalLightPos","LOCALLIGHTPOS",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},
    {"ShadowVolumeOffset","SHADOWVOLUMEOFFSET",ParameterKind::Scalar,ScalarKind::Float,1u,1u,0u,false,{},"",{}},
    {"DiffuseColour","DIFFUSECOLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},

};
const TechniqueDesc xboxVolumeTechniques[]={{"debugShadowVolume",1,0,xboxdebugShadowVolumePasses},{"debugRenderStencilBuffer",1,0,xboxdebugRenderStencilBufferPasses},{"StencilShadowVolumeMultiPass",1,0,xboxStencilShadowVolumeMultiPassPasses},{"StencilShadowVolume2Sided",1,0,xboxStencilShadowVolume2SidedPasses},{"debugShadowMapMesh",1,0,xboxdebugShadowMapMeshPasses},{"shadowMapMesh",1,0,xboxshadowMapMeshPasses}};
const UniformBinding screenShadowFFields[] = {
    {"ShadowColour",0u,0u,ScalarKind::Float,0u},
    {"ShadowColour",1u,1u,ScalarKind::Float,0u},
    {"ShadowColour",2u,2u,ScalarKind::Float,0u},
    {"ShadowColour",3u,3u,ScalarKind::Float,0u},
};
const PassDesc xboxdebugRenderStencilBufferScreenPasses[]={
    {"p0",203u,204u,{},{},{},{},false,SurfaceVertexLayout::PositionColourUv2},
};
const ParameterDesc xboxScreenShadowParameters[] = {
    {"ShadowColour","SHADOWVOLUME_COLOUR",ParameterKind::Vector,ScalarKind::Float,1u,4u,0u,false,{},"",{}},

};
const TechniqueDesc xboxScreenShadowTechniques[]={{"debugRenderStencilBuffer",1,0,xboxdebugRenderStencilBufferScreenPasses}};
const UniformBinding skyTagFFields[] = {
    {"Brightness",0u,0u,ScalarKind::Float,0u},
};
const PipelineBinding xboxSkyTagPipeline[]={{gpu::PipelineProperty::AlphaTest,{"",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::AlphaReference,{"",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::BlendEnabled,{"",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::BlendSource,{"",0u,1u,ScalarKind::Integer}},{gpu::PipelineProperty::BlendDestination,{"",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::ColourMask,{"ColorWriteMode",0u,0u,ScalarKind::Integer}},{gpu::PipelineProperty::DepthWrite,{"",0u,1u,ScalarKind::Integer}}};
const PassDesc xboxSkyTagPasses[]={{"p0",115u,205u,xboxSkyTagPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
const UniformBinding boneDepthVFields[] = {
    {"WorldViewProj",0u,0u,ScalarKind::Float,0u},
    {"WorldViewProj",1u,4u,ScalarKind::Float,0u},
    {"WorldViewProj",2u,8u,ScalarKind::Float,0u},
    {"WorldViewProj",3u,12u,ScalarKind::Float,0u},
    {"WorldViewProj",4u,1u,ScalarKind::Float,0u},
    {"WorldViewProj",5u,5u,ScalarKind::Float,0u},
    {"WorldViewProj",6u,9u,ScalarKind::Float,0u},
    {"WorldViewProj",7u,13u,ScalarKind::Float,0u},
    {"WorldViewProj",8u,2u,ScalarKind::Float,0u},
    {"WorldViewProj",9u,6u,ScalarKind::Float,0u},
    {"WorldViewProj",10u,10u,ScalarKind::Float,0u},
    {"WorldViewProj",11u,14u,ScalarKind::Float,0u},
    {"WorldViewProj",12u,3u,ScalarKind::Float,0u},
    {"WorldViewProj",13u,7u,ScalarKind::Float,0u},
    {"WorldViewProj",14u,11u,ScalarKind::Float,0u},
    {"WorldViewProj",15u,15u,ScalarKind::Float,0u},
    {"BlendMatrices",0u,16u,ScalarKind::Float,0u},
    {"BlendMatrices",1u,20u,ScalarKind::Float,0u},
    {"BlendMatrices",2u,24u,ScalarKind::Float,0u},
    {"BlendMatrices",3u,28u,ScalarKind::Float,0u},
    {"BlendMatrices",4u,17u,ScalarKind::Float,0u},
    {"BlendMatrices",5u,21u,ScalarKind::Float,0u},
    {"BlendMatrices",6u,25u,ScalarKind::Float,0u},
    {"BlendMatrices",7u,29u,ScalarKind::Float,0u},
    {"BlendMatrices",8u,18u,ScalarKind::Float,0u},
    {"BlendMatrices",9u,22u,ScalarKind::Float,0u},
    {"BlendMatrices",10u,26u,ScalarKind::Float,0u},
    {"BlendMatrices",11u,30u,ScalarKind::Float,0u},
    {"BlendMatrices",12u,19u,ScalarKind::Float,0u},
    {"BlendMatrices",13u,23u,ScalarKind::Float,0u},
    {"BlendMatrices",14u,27u,ScalarKind::Float,0u},
    {"BlendMatrices",15u,31u,ScalarKind::Float,0u},
    {"BlendMatrices",16u,32u,ScalarKind::Float,0u},
    {"BlendMatrices",17u,36u,ScalarKind::Float,0u},
    {"BlendMatrices",18u,40u,ScalarKind::Float,0u},
    {"BlendMatrices",19u,44u,ScalarKind::Float,0u},
    {"BlendMatrices",20u,33u,ScalarKind::Float,0u},
    {"BlendMatrices",21u,37u,ScalarKind::Float,0u},
    {"BlendMatrices",22u,41u,ScalarKind::Float,0u},
    {"BlendMatrices",23u,45u,ScalarKind::Float,0u},
    {"BlendMatrices",24u,34u,ScalarKind::Float,0u},
    {"BlendMatrices",25u,38u,ScalarKind::Float,0u},
    {"BlendMatrices",26u,42u,ScalarKind::Float,0u},
    {"BlendMatrices",27u,46u,ScalarKind::Float,0u},
    {"BlendMatrices",28u,35u,ScalarKind::Float,0u},
    {"BlendMatrices",29u,39u,ScalarKind::Float,0u},
    {"BlendMatrices",30u,43u,ScalarKind::Float,0u},
    {"BlendMatrices",31u,47u,ScalarKind::Float,0u},
    {"BlendMatrices",32u,48u,ScalarKind::Float,0u},
    {"BlendMatrices",33u,52u,ScalarKind::Float,0u},
    {"BlendMatrices",34u,56u,ScalarKind::Float,0u},
    {"BlendMatrices",35u,60u,ScalarKind::Float,0u},
    {"BlendMatrices",36u,49u,ScalarKind::Float,0u},
    {"BlendMatrices",37u,53u,ScalarKind::Float,0u},
    {"BlendMatrices",38u,57u,ScalarKind::Float,0u},
    {"BlendMatrices",39u,61u,ScalarKind::Float,0u},
    {"BlendMatrices",40u,50u,ScalarKind::Float,0u},
    {"BlendMatrices",41u,54u,ScalarKind::Float,0u},
    {"BlendMatrices",42u,58u,ScalarKind::Float,0u},
    {"BlendMatrices",43u,62u,ScalarKind::Float,0u},
    {"BlendMatrices",44u,51u,ScalarKind::Float,0u},
    {"BlendMatrices",45u,55u,ScalarKind::Float,0u},
    {"BlendMatrices",46u,59u,ScalarKind::Float,0u},
    {"BlendMatrices",47u,63u,ScalarKind::Float,0u},
    {"BlendMatrices",48u,64u,ScalarKind::Float,0u},
    {"BlendMatrices",49u,68u,ScalarKind::Float,0u},
    {"BlendMatrices",50u,72u,ScalarKind::Float,0u},
    {"BlendMatrices",51u,76u,ScalarKind::Float,0u},
    {"BlendMatrices",52u,65u,ScalarKind::Float,0u},
    {"BlendMatrices",53u,69u,ScalarKind::Float,0u},
    {"BlendMatrices",54u,73u,ScalarKind::Float,0u},
    {"BlendMatrices",55u,77u,ScalarKind::Float,0u},
    {"BlendMatrices",56u,66u,ScalarKind::Float,0u},
    {"BlendMatrices",57u,70u,ScalarKind::Float,0u},
    {"BlendMatrices",58u,74u,ScalarKind::Float,0u},
    {"BlendMatrices",59u,78u,ScalarKind::Float,0u},
    {"BlendMatrices",60u,67u,ScalarKind::Float,0u},
    {"BlendMatrices",61u,71u,ScalarKind::Float,0u},
    {"BlendMatrices",62u,75u,ScalarKind::Float,0u},
    {"BlendMatrices",63u,79u,ScalarKind::Float,0u},
    {"BlendMatrices",64u,80u,ScalarKind::Float,0u},
    {"BlendMatrices",65u,84u,ScalarKind::Float,0u},
    {"BlendMatrices",66u,88u,ScalarKind::Float,0u},
    {"BlendMatrices",67u,92u,ScalarKind::Float,0u},
    {"BlendMatrices",68u,81u,ScalarKind::Float,0u},
    {"BlendMatrices",69u,85u,ScalarKind::Float,0u},
    {"BlendMatrices",70u,89u,ScalarKind::Float,0u},
    {"BlendMatrices",71u,93u,ScalarKind::Float,0u},
    {"BlendMatrices",72u,82u,ScalarKind::Float,0u},
    {"BlendMatrices",73u,86u,ScalarKind::Float,0u},
    {"BlendMatrices",74u,90u,ScalarKind::Float,0u},
    {"BlendMatrices",75u,94u,ScalarKind::Float,0u},
    {"BlendMatrices",76u,83u,ScalarKind::Float,0u},
    {"BlendMatrices",77u,87u,ScalarKind::Float,0u},
    {"BlendMatrices",78u,91u,ScalarKind::Float,0u},
    {"BlendMatrices",79u,95u,ScalarKind::Float,0u},
    {"BlendMatrices",80u,96u,ScalarKind::Float,0u},
    {"BlendMatrices",81u,100u,ScalarKind::Float,0u},
    {"BlendMatrices",82u,104u,ScalarKind::Float,0u},
    {"BlendMatrices",83u,108u,ScalarKind::Float,0u},
    {"BlendMatrices",84u,97u,ScalarKind::Float,0u},
    {"BlendMatrices",85u,101u,ScalarKind::Float,0u},
    {"BlendMatrices",86u,105u,ScalarKind::Float,0u},
    {"BlendMatrices",87u,109u,ScalarKind::Float,0u},
    {"BlendMatrices",88u,98u,ScalarKind::Float,0u},
    {"BlendMatrices",89u,102u,ScalarKind::Float,0u},
    {"BlendMatrices",90u,106u,ScalarKind::Float,0u},
    {"BlendMatrices",91u,110u,ScalarKind::Float,0u},
    {"BlendMatrices",92u,99u,ScalarKind::Float,0u},
    {"BlendMatrices",93u,103u,ScalarKind::Float,0u},
    {"BlendMatrices",94u,107u,ScalarKind::Float,0u},
    {"BlendMatrices",95u,111u,ScalarKind::Float,0u},
    {"BlendMatrices",96u,112u,ScalarKind::Float,0u},
    {"BlendMatrices",97u,116u,ScalarKind::Float,0u},
    {"BlendMatrices",98u,120u,ScalarKind::Float,0u},
    {"BlendMatrices",99u,124u,ScalarKind::Float,0u},
    {"BlendMatrices",100u,113u,ScalarKind::Float,0u},
    {"BlendMatrices",101u,117u,ScalarKind::Float,0u},
    {"BlendMatrices",102u,121u,ScalarKind::Float,0u},
    {"BlendMatrices",103u,125u,ScalarKind::Float,0u},
    {"BlendMatrices",104u,114u,ScalarKind::Float,0u},
    {"BlendMatrices",105u,118u,ScalarKind::Float,0u},
    {"BlendMatrices",106u,122u,ScalarKind::Float,0u},
    {"BlendMatrices",107u,126u,ScalarKind::Float,0u},
    {"BlendMatrices",108u,115u,ScalarKind::Float,0u},
    {"BlendMatrices",109u,119u,ScalarKind::Float,0u},
    {"BlendMatrices",110u,123u,ScalarKind::Float,0u},
    {"BlendMatrices",111u,127u,ScalarKind::Float,0u},
    {"BlendMatrices",112u,128u,ScalarKind::Float,0u},
    {"BlendMatrices",113u,132u,ScalarKind::Float,0u},
    {"BlendMatrices",114u,136u,ScalarKind::Float,0u},
    {"BlendMatrices",115u,140u,ScalarKind::Float,0u},
    {"BlendMatrices",116u,129u,ScalarKind::Float,0u},
    {"BlendMatrices",117u,133u,ScalarKind::Float,0u},
    {"BlendMatrices",118u,137u,ScalarKind::Float,0u},
    {"BlendMatrices",119u,141u,ScalarKind::Float,0u},
    {"BlendMatrices",120u,130u,ScalarKind::Float,0u},
    {"BlendMatrices",121u,134u,ScalarKind::Float,0u},
    {"BlendMatrices",122u,138u,ScalarKind::Float,0u},
    {"BlendMatrices",123u,142u,ScalarKind::Float,0u},
    {"BlendMatrices",124u,131u,ScalarKind::Float,0u},
    {"BlendMatrices",125u,135u,ScalarKind::Float,0u},
    {"BlendMatrices",126u,139u,ScalarKind::Float,0u},
    {"BlendMatrices",127u,143u,ScalarKind::Float,0u},
    {"BlendMatrices",128u,144u,ScalarKind::Float,0u},
    {"BlendMatrices",129u,148u,ScalarKind::Float,0u},
    {"BlendMatrices",130u,152u,ScalarKind::Float,0u},
    {"BlendMatrices",131u,156u,ScalarKind::Float,0u},
    {"BlendMatrices",132u,145u,ScalarKind::Float,0u},
    {"BlendMatrices",133u,149u,ScalarKind::Float,0u},
    {"BlendMatrices",134u,153u,ScalarKind::Float,0u},
    {"BlendMatrices",135u,157u,ScalarKind::Float,0u},
    {"BlendMatrices",136u,146u,ScalarKind::Float,0u},
    {"BlendMatrices",137u,150u,ScalarKind::Float,0u},
    {"BlendMatrices",138u,154u,ScalarKind::Float,0u},
    {"BlendMatrices",139u,158u,ScalarKind::Float,0u},
    {"BlendMatrices",140u,147u,ScalarKind::Float,0u},
    {"BlendMatrices",141u,151u,ScalarKind::Float,0u},
    {"BlendMatrices",142u,155u,ScalarKind::Float,0u},
    {"BlendMatrices",143u,159u,ScalarKind::Float,0u},
    {"BlendMatrices",144u,160u,ScalarKind::Float,0u},
    {"BlendMatrices",145u,164u,ScalarKind::Float,0u},
    {"BlendMatrices",146u,168u,ScalarKind::Float,0u},
    {"BlendMatrices",147u,172u,ScalarKind::Float,0u},
    {"BlendMatrices",148u,161u,ScalarKind::Float,0u},
    {"BlendMatrices",149u,165u,ScalarKind::Float,0u},
    {"BlendMatrices",150u,169u,ScalarKind::Float,0u},
    {"BlendMatrices",151u,173u,ScalarKind::Float,0u},
    {"BlendMatrices",152u,162u,ScalarKind::Float,0u},
    {"BlendMatrices",153u,166u,ScalarKind::Float,0u},
    {"BlendMatrices",154u,170u,ScalarKind::Float,0u},
    {"BlendMatrices",155u,174u,ScalarKind::Float,0u},
    {"BlendMatrices",156u,163u,ScalarKind::Float,0u},
    {"BlendMatrices",157u,167u,ScalarKind::Float,0u},
    {"BlendMatrices",158u,171u,ScalarKind::Float,0u},
    {"BlendMatrices",159u,175u,ScalarKind::Float,0u},
    {"BlendMatrices",160u,176u,ScalarKind::Float,0u},
    {"BlendMatrices",161u,180u,ScalarKind::Float,0u},
    {"BlendMatrices",162u,184u,ScalarKind::Float,0u},
    {"BlendMatrices",163u,188u,ScalarKind::Float,0u},
    {"BlendMatrices",164u,177u,ScalarKind::Float,0u},
    {"BlendMatrices",165u,181u,ScalarKind::Float,0u},
    {"BlendMatrices",166u,185u,ScalarKind::Float,0u},
    {"BlendMatrices",167u,189u,ScalarKind::Float,0u},
    {"BlendMatrices",168u,178u,ScalarKind::Float,0u},
    {"BlendMatrices",169u,182u,ScalarKind::Float,0u},
    {"BlendMatrices",170u,186u,ScalarKind::Float,0u},
    {"BlendMatrices",171u,190u,ScalarKind::Float,0u},
    {"BlendMatrices",172u,179u,ScalarKind::Float,0u},
    {"BlendMatrices",173u,183u,ScalarKind::Float,0u},
    {"BlendMatrices",174u,187u,ScalarKind::Float,0u},
    {"BlendMatrices",175u,191u,ScalarKind::Float,0u},
    {"BlendMatrices",176u,192u,ScalarKind::Float,0u},
    {"BlendMatrices",177u,196u,ScalarKind::Float,0u},
    {"BlendMatrices",178u,200u,ScalarKind::Float,0u},
    {"BlendMatrices",179u,204u,ScalarKind::Float,0u},
    {"BlendMatrices",180u,193u,ScalarKind::Float,0u},
    {"BlendMatrices",181u,197u,ScalarKind::Float,0u},
    {"BlendMatrices",182u,201u,ScalarKind::Float,0u},
    {"BlendMatrices",183u,205u,ScalarKind::Float,0u},
    {"BlendMatrices",184u,194u,ScalarKind::Float,0u},
    {"BlendMatrices",185u,198u,ScalarKind::Float,0u},
    {"BlendMatrices",186u,202u,ScalarKind::Float,0u},
    {"BlendMatrices",187u,206u,ScalarKind::Float,0u},
    {"BlendMatrices",188u,195u,ScalarKind::Float,0u},
    {"BlendMatrices",189u,199u,ScalarKind::Float,0u},
    {"BlendMatrices",190u,203u,ScalarKind::Float,0u},
    {"BlendMatrices",191u,207u,ScalarKind::Float,0u},
    {"BlendMatrices",192u,208u,ScalarKind::Float,0u},
    {"BlendMatrices",193u,212u,ScalarKind::Float,0u},
    {"BlendMatrices",194u,216u,ScalarKind::Float,0u},
    {"BlendMatrices",195u,220u,ScalarKind::Float,0u},
    {"BlendMatrices",196u,209u,ScalarKind::Float,0u},
    {"BlendMatrices",197u,213u,ScalarKind::Float,0u},
    {"BlendMatrices",198u,217u,ScalarKind::Float,0u},
    {"BlendMatrices",199u,221u,ScalarKind::Float,0u},
    {"BlendMatrices",200u,210u,ScalarKind::Float,0u},
    {"BlendMatrices",201u,214u,ScalarKind::Float,0u},
    {"BlendMatrices",202u,218u,ScalarKind::Float,0u},
    {"BlendMatrices",203u,222u,ScalarKind::Float,0u},
    {"BlendMatrices",204u,211u,ScalarKind::Float,0u},
    {"BlendMatrices",205u,215u,ScalarKind::Float,0u},
    {"BlendMatrices",206u,219u,ScalarKind::Float,0u},
    {"BlendMatrices",207u,223u,ScalarKind::Float,0u},
    {"BlendMatrices",208u,224u,ScalarKind::Float,0u},
    {"BlendMatrices",209u,228u,ScalarKind::Float,0u},
    {"BlendMatrices",210u,232u,ScalarKind::Float,0u},
    {"BlendMatrices",211u,236u,ScalarKind::Float,0u},
    {"BlendMatrices",212u,225u,ScalarKind::Float,0u},
    {"BlendMatrices",213u,229u,ScalarKind::Float,0u},
    {"BlendMatrices",214u,233u,ScalarKind::Float,0u},
    {"BlendMatrices",215u,237u,ScalarKind::Float,0u},
    {"BlendMatrices",216u,226u,ScalarKind::Float,0u},
    {"BlendMatrices",217u,230u,ScalarKind::Float,0u},
    {"BlendMatrices",218u,234u,ScalarKind::Float,0u},
    {"BlendMatrices",219u,238u,ScalarKind::Float,0u},
    {"BlendMatrices",220u,227u,ScalarKind::Float,0u},
    {"BlendMatrices",221u,231u,ScalarKind::Float,0u},
    {"BlendMatrices",222u,235u,ScalarKind::Float,0u},
    {"BlendMatrices",223u,239u,ScalarKind::Float,0u},
    {"BlendMatrices",224u,240u,ScalarKind::Float,0u},
    {"BlendMatrices",225u,244u,ScalarKind::Float,0u},
    {"BlendMatrices",226u,248u,ScalarKind::Float,0u},
    {"BlendMatrices",227u,252u,ScalarKind::Float,0u},
    {"BlendMatrices",228u,241u,ScalarKind::Float,0u},
    {"BlendMatrices",229u,245u,ScalarKind::Float,0u},
    {"BlendMatrices",230u,249u,ScalarKind::Float,0u},
    {"BlendMatrices",231u,253u,ScalarKind::Float,0u},
    {"BlendMatrices",232u,242u,ScalarKind::Float,0u},
    {"BlendMatrices",233u,246u,ScalarKind::Float,0u},
    {"BlendMatrices",234u,250u,ScalarKind::Float,0u},
    {"BlendMatrices",235u,254u,ScalarKind::Float,0u},
    {"BlendMatrices",236u,243u,ScalarKind::Float,0u},
    {"BlendMatrices",237u,247u,ScalarKind::Float,0u},
    {"BlendMatrices",238u,251u,ScalarKind::Float,0u},
    {"BlendMatrices",239u,255u,ScalarKind::Float,0u},
    {"BlendMatrices",240u,256u,ScalarKind::Float,0u},
    {"BlendMatrices",241u,260u,ScalarKind::Float,0u},
    {"BlendMatrices",242u,264u,ScalarKind::Float,0u},
    {"BlendMatrices",243u,268u,ScalarKind::Float,0u},
    {"BlendMatrices",244u,257u,ScalarKind::Float,0u},
    {"BlendMatrices",245u,261u,ScalarKind::Float,0u},
    {"BlendMatrices",246u,265u,ScalarKind::Float,0u},
    {"BlendMatrices",247u,269u,ScalarKind::Float,0u},
    {"BlendMatrices",248u,258u,ScalarKind::Float,0u},
    {"BlendMatrices",249u,262u,ScalarKind::Float,0u},
    {"BlendMatrices",250u,266u,ScalarKind::Float,0u},
    {"BlendMatrices",251u,270u,ScalarKind::Float,0u},
    {"BlendMatrices",252u,259u,ScalarKind::Float,0u},
    {"BlendMatrices",253u,263u,ScalarKind::Float,0u},
    {"BlendMatrices",254u,267u,ScalarKind::Float,0u},
    {"BlendMatrices",255u,271u,ScalarKind::Float,0u},
};
const VertexInput xboxBoneDepthInputs[]={{0u,0u,0u,false},{5u,0u,3u,false},{1u,0u,4u,false},{2u,0u,5u,false}};
const PipelineBinding xboxBoneDepthPipeline[]={
    {gpu::PipelineProperty::FogEnabled,{"",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaTest,{"BlendState",0u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::AlphaReference,{"BlendState",1u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendEnabled,{"BlendState",2u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendSource,{"BlendState",3u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::BlendDestination,{"BlendState",4u,0u,ScalarKind::Integer}},
    {gpu::PipelineProperty::Cull,{"Cull_Mode",0u,0u,ScalarKind::Integer}},
{gpu::PipelineProperty::DepthWrite,{"",0u,1u,ScalarKind::Integer}},{gpu::PipelineProperty::ColourMask,{"",0u,0u,ScalarKind::Integer}}};
const PassDesc xboxBoneDepthPasses[]={{"p0",206u,183u,xboxBoneDepthPipeline,{},{},{},false,SurfaceVertexLayout::PositionColourUv2}};
const TechniqueDesc xboxTechniques[] = {
    {"tag_hdr",1,0,xboxSkyTagPasses},
    {"RenderLightSkinned",1,0,xboxBoneDepthPasses},

    {"ZPrePass",1,0,xboxZPrePassPasses},
    {"RenderVertexColour",1,0,xboxRenderVertexColourPasses},
    {"RenderLight",1,0,xboxRenderLightPasses},
    {"RenderLightAlphaTex",1,0,xboxRenderLightAlphaTexPasses},
    {"RenderWhite",1,0,xboxRenderWhitePasses},
    {"RenderWhiteAlphaTex",1,0,xboxRenderWhiteAlphaTexPasses},
    {"RenderTexelDensity",1,0,xboxRenderTexelDensityPasses},
    {"screen_poly_rgba_texture",1,0,xboxscreen_poly_rgba_texturePasses},
    {"screen_poly_alpha_texture",1,0,xboxscreen_poly_alpha_texturePasses},
    {"screen_poly_1d_texture",1,0,xboxscreen_poly_1d_texturePasses},
    {"screen_poly_fp32_texture",1,0,xboxscreen_poly_fp32_texturePasses},
    {"screen_poly_multiply_textures_alpha",1,0,xboxscreen_poly_multiply_textures_alphaPasses},
    {"screen_poly_alpha",1,0,xboxscreen_poly_alphaPasses},
    {"screen_poly_double",1,0,xboxscreen_poly_doublePasses},
    {"debugShadowVolume",1,0,xboxdebugShadowVolumePasses},
    {"debugRenderStencilBuffer",1,0,xboxdebugRenderStencilBufferPasses},
    {"StencilShadowVolumeMultiPass",1,0,xboxStencilShadowVolumeMultiPassPasses},
    {"StencilShadowVolume2Sided",1,0,xboxStencilShadowVolume2SidedPasses},
    {"debugShadowMapMesh",1,0,xboxdebugShadowMapMeshPasses},
    {"shadowMapMesh",1,0,xboxshadowMapMeshPasses},
    {"debugRenderStencilBufferScreen",1,0,xboxdebugRenderStencilBufferScreenPasses},

    {"watersea",1,1,xboxWaterPasses},
    {"standard",1,0,xboxStandardPasses},
    {"world",1,0,xboxBonePasses},

    {"Grass",1,0,xboxGrassPasses},
    {"GrassTransition",1,0,xboxGrassTransitionPasses},
    {"GrassTransitionNoNormalmap",1,0,xboxGrassTransitionNoNormalmapPasses},

    {"sky",1,0,xboxSkyPasses},
    {"standard",1,0,xboxTreesPasses},
    {"world",1,0,xboxFullWorldPasses},
    {"worldnormalmap",1,2,xboxNormalPasses},
    {"dryroad",1,0,xboxDryRoadPasses},
    {"wetroad",1,0,xboxWetRoadPasses},
    {"lowlod",1,0,xboxNormalLowlodPasses},
    {"lowlod",1,0,xboxRoadLowlodPasses},
    {"car",1,0,xboxCarPasses},
    {"carnormalmap",1,0,xboxCarNormalPasses},
    {"lowlod",1,0,xboxCarLowlodPasses},
    {"lowlod",1,0,xboxCarNormalLowlodPasses},
    {"rvm",1,0,xboxCarRvmPasses},
    {"rvm_no_cubemap",1,0,xboxCarRvmNoCubePasses},
    {"world",1,0,xboxGlassPasses},
    {"particles",1,1,xboxParticlePasses},
    {"noshadow",1,0,xboxParticleNoshadowPasses},
    {"onscreen_distort",1,0,xboxRainPasses},
};
const TechniqueDesc xboxOwnercarTechniques[]={
    {"car",1,0,xboxCarPasses},
    {"lowlod",1,0,xboxCarLowlodPasses},
    {"rvm",1,0,xboxCarRvmPasses},
    {"rvm_no_cubemap",1,0,xboxCarRvmNoCubePasses},
};
const TechniqueDesc xboxOwnercarnormalmapTechniques[]={
    {"carnormalmap",1,0,xboxCarNormalPasses},
    {"lowlod",1,0,xboxCarNormalLowlodPasses},
    {"rvm",1,0,xboxCarRvmPasses},
    {"rvm_no_cubemap",1,0,xboxCarRvmNoCubePasses},
};
const TechniqueDesc xboxOwnerworldprelitTechniques[]={{"standard",1,0,xboxWorldPrelitPasses}};
// The one-stage FE glyph producer (00585d60 -> 00582660) never writes UV1.
// Its FE setup binds the same opaque BASEPOLY as worldprelit, so use that
// exact constant-mask specialization. Only fe_mask samples a secondary map.
const TechniqueDesc xboxOwnerfeTechniques[]={
    {"standard",1,0,xboxWorldPrelitPasses},
};
const TechniqueDesc xboxOwnerfeMaskTechniques[]={
    {"standard",1,0,xboxStandardPasses},
};
const TechniqueDesc xboxOwnerglossywindowTechniques[]={
    {"world",1,0,xboxGlassPasses},
};
const TechniqueDesc xboxOwnerparticlesTechniques[]={
    {"particles",1,1,xboxParticlePasses},
    {"noshadow",1,0,xboxParticleNoshadowPasses},
    {"onscreen_distort",1,0,xboxRainPasses},
};
const TechniqueDesc xboxOwnerskyboxTechniques[]={
    {"sky",1,0,xboxSkyPasses},
    {"tag_hdr",1,0,xboxSkyTagPasses},
};
const TechniqueDesc xboxOwnertreeTechniques[]={
    {"standard",1,0,xboxTreesPasses},
};
const TechniqueDesc xboxOwnerworldTechniques[]={
    {"world",1,0,xboxFullWorldPasses},
};
const TechniqueDesc xboxOwnerworldboneTechniques[]={
    {"world",1,0,xboxBonePasses},
    {"RenderLightSkinned",1,0,xboxBoneDepthPasses},
};
const TechniqueDesc xboxOwnerworldnormalmapTechniques[]={
    {"worldnormalmap",1,2,xboxNormalPasses},
    {"lowlod",1,0,xboxNormalLowlodPasses},
};
const TechniqueDesc xboxOwnerworldreflectTechniques[]={
    {"dryroad",1,0,xboxDryRoadPasses},
    {"wetroad",1,0,xboxWetRoadPasses},
    {"lowlod",1,0,xboxRoadLowlodPasses},
};
// Witness: supplied X360Stuff.asi LoadShader0x10032990 and setup0x10039190..0x100394a4.
// The31-record PC table is0x008f9b60 (stride0x90); setup explicitly renames
// replacement files and repurposes five formerly unused depth-owner slots.
const XboxMaterialSource xboxMaterialSources[]={
    {"car","car.fx",XboxMaterialOrigin::Replacement},
    {"car_shadow_map","car_shadow_map.fx",XboxMaterialOrigin::Inherited},
    {"cardepth","carnormalmap.fx",XboxMaterialOrigin::Repurposed},
    {"fe","standard.fx",XboxMaterialOrigin::Replacement},
    {"fe_mask","standard.fx",XboxMaterialOrigin::Replacement},
    {"filter","filter.fx",XboxMaterialOrigin::Inherited},
    {"glossywindow","glassreflectshader.fx",XboxMaterialOrigin::Replacement},
    {"glossywindowdepth","debugPoly.fx",XboxMaterialOrigin::Repurposed},
    {"overbright","overbright.fx",XboxMaterialOrigin::Inherited},
    {"particles","particles.fx",XboxMaterialOrigin::Replacement},
    {"rain_drop","rain_drop.fx",XboxMaterialOrigin::Inherited},
    {"runwaylight","runwaylight.fx",XboxMaterialOrigin::Inherited},
    {"screenfilter","screenfilter.fx",XboxMaterialOrigin::Inherited},
    {"shadow_cg","shadow_cg.fx",XboxMaterialOrigin::Inherited},
    {"shadow_map_mesh_depth","shadow_map_mesh_depth.fx",XboxMaterialOrigin::Inherited},
    {"shadow_map_mesh","shadow_map_mesh.fx",XboxMaterialOrigin::Inherited},
    {"skybox_cg","skybox_cg.fx",XboxMaterialOrigin::Inherited},
    {"skybox","sky.fx",XboxMaterialOrigin::Replacement},
    {"tree","trees.fx",XboxMaterialOrigin::Replacement},
    {"treedepth","grass.fx",XboxMaterialOrigin::Repurposed},
    {"visualtreatment","visualtreatment.fx",XboxMaterialOrigin::TreatmentGraph},
    {"world","world.fx",XboxMaterialOrigin::Replacement},
    {"worldbone","worldbone.fx",XboxMaterialOrigin::Replacement},
    {"worlddepth","waterseashader.fx",XboxMaterialOrigin::Repurposed},
    {"worldmin","worldmin.fx",XboxMaterialOrigin::Inherited},
    {"worldnofog","world.fx",XboxMaterialOrigin::Replacement},
    {"worldnormalmap","worldnormalmap.fx",XboxMaterialOrigin::Replacement},
    {"worldnormalmapdepth","grass.fx",XboxMaterialOrigin::Repurposed},
    {"worldnormalmapnofog","worldnormalmap.fx",XboxMaterialOrigin::Replacement},
    {"worldprelit","standard.fx",XboxMaterialOrigin::Replacement},
    {"worldreflect","worldreflect.fx",XboxMaterialOrigin::Replacement},
};
static_assert(std::size(xboxMaterialSources)==std::size(materials));
// Semantic helper objects are independent of ASI's repurposed mesh slots24..28.
// The baseline alpha helpers use FS59's texkill; the other three use opaque FS11/32.
// Shadow routes retain source CullNONE and conditional alpha semantics. ZPrePass
// remains a distinct camera prepass with Cull_Mode and AlphaTestFALSE.
const MaterialDesc xboxMaterials[] = {
    {"cardepth",material2parameters,{xboxSharedTechniques+2,1}},
    {"glossywindowdepth",material7parameters,{xboxSharedTechniques+2,1}},
    {"worldnormalmapdepth",material27parameters,{xboxSharedTechniques+2,1}},
    {"worlddepth",material23parameters,{xboxSharedTechniques+3,1}},
    {"treedepth",material19parameters,{xboxSharedTechniques+3,1}},
    {"fe_mask",material3parameters,xboxOwnerfeMaskTechniques},
    {"worldprelit",material3parameters,xboxOwnerworldprelitTechniques},
    {"worldnofog",xboxWorldPhaseParameters,xboxOwnerworldTechniques},
    {"worldnormalmapnofog",xboxNormalPhaseParameters,xboxOwnerworldnormalmapTechniques},
    {"WaterSeaShader",xboxWaterParameters,xboxWaterTechniques},
    {"GrassNormalMap",xboxGrassPhaseParameters,xboxGrassTechniques},
    {"Grass",xboxGrassPhaseParameters,xboxGrassTechniques},
    {"CarNormalMap",xboxCarNormalPhaseParameters,xboxOwnercarnormalmapTechniques},
    {"DebugPoly",xboxDebugParameters,xboxDebugTechniques},
    {"car",xboxCarNormalPhaseParameters,xboxOwnercarTechniques},
    {"carnormalmap",xboxCarNormalPhaseParameters,xboxOwnercarnormalmapTechniques},
    {"fe",material3parameters,xboxOwnerfeTechniques},
    {"glossywindow",xboxWindowPhaseParameters,xboxOwnerglossywindowTechniques},
    {"particles",material9parameters,xboxOwnerparticlesTechniques},
    {"skybox",material17parameters,xboxOwnerskyboxTechniques},
    {"tree",xboxTreePhaseParameters,xboxOwnertreeTechniques},
    {"world",xboxWorldPhaseParameters,xboxOwnerworldTechniques},
    {"worldbone",xboxBoneParameters,xboxOwnerworldboneTechniques},
    {"worldnormalmap",xboxNormalPhaseParameters,xboxOwnerworldnormalmapTechniques},
    {"worldreflect",xboxReflectPhaseParameters,xboxOwnerworldreflectTechniques},

    {"shared_depth",xboxSharedParameters,xboxSharedTechniques},
    {"debugPoly",xboxDebugParameters,xboxDebugTechniques},
    {"shadowvolume",xboxVolumeParameters,xboxVolumeTechniques},
    {"shadowscreenfilter",xboxScreenShadowParameters,xboxScreenShadowTechniques},
    {"watersea",xboxWaterParameters,xboxWaterTechniques},
    {"grass",xboxGrassPhaseParameters,xboxGrassTechniques},
};
const Shader shaders[] = {
    {{vkshader0},{glshader0},inputs0,88u,uniforms0,{}},
    {{vkshader1},{glshader1},{},0u,{},shaderTextures1},
    {{vkshader2},{glshader2},inputs2,104u,uniforms2,{}},
    {{vkshader3},{glshader3},{},4u,uniforms3,shaderTextures3},
    {{vkshader4},{glshader4},{},8u,uniforms4,shaderTextures4},
    {{vkshader5},{glshader5},{},8u,uniforms5,shaderTextures5},
    {{vkshader6},{glshader6},{},4u,uniforms6,shaderTextures6},
    {{vkshader7},{glshader7},{},4u,uniforms7,shaderTextures7},
    {{vkshader8},{glshader8},inputs8,16u,uniforms8,{}},
    {{vkshader9},{glshader9},{},0u,{},{}},
    {{vkshader10},{glshader10},inputs10,16u,uniforms10,{}},
    {{vkshader11},{glshader11},{},0u,{},{}},
    {{vkshader12},{glshader12},inputs12,20u,uniforms12,{}},
    {{vkshader13},{glshader13},{},0u,{},{}},
    {{vkshader14},{glshader14},inputs14,16u,uniforms14,{}},
    {{vkshader15},{glshader15},{},0u,{},shaderTextures15},
    {{vkshader16},{glshader16},inputs16,0u,{},{}},
    {{vkshader17},{glshader17},{},4u,uniforms17,shaderTextures17},
    {{vkshader18},{glshader18},{},8u,uniforms18,shaderTextures18},
    {{vkshader19},{glshader19},{},12u,uniforms19,shaderTextures19},
    {{vkshader20},{glshader20},{},16u,uniforms20,shaderTextures20},
    {{vkshader21},{glshader21},{},20u,uniforms21,shaderTextures21},
    {{vkshader22},{glshader22},{},16u,uniforms22,shaderTextures22},
    {{vkshader23},{glshader23},inputs23,60u,uniforms23,{}},
    {{vkshader24},{glshader24},{},0u,{},shaderTextures24},
    {{vkshader25},{glshader25},inputs25,76u,uniforms25,{}},
    {{vkshader26},{glshader26},{},4u,uniforms26,shaderTextures26},
    {{vkshader27},{glshader27},inputs27,76u,uniforms27,{}},
    {{vkshader28},{glshader28},{},8u,uniforms28,shaderTextures28},
    {{vkshader29},{glshader29},{},8u,uniforms29,shaderTextures29},
    {{vkshader30},{glshader30},{},4u,uniforms30,shaderTextures30},
    {{vkshader31},{glshader31},{},4u,uniforms31,shaderTextures31},
    {{vkshader32},{glshader32},{},0u,{},{}},
    {{vkshader33},{glshader33},{},8u,uniforms33,shaderTextures33},
    {{vkshader34},{glshader34},inputs34,16u,uniforms34,{}},
    {{vkshader35},{glshader35},{},0u,{},shaderTextures35},
    {{vkshader36},{glshader36},inputs36,32u,uniforms36,{}},
    {{vkshader37},{glshader37},{},0u,{},shaderTextures37},
    {{vkshader38},{glshader38},{},0u,{},shaderTextures38},
    {{vkshader39},{glshader39},inputs39,0u,{},{}},
    {{vkshader40},{glshader40},{},8u,uniforms40,shaderTextures40},
    {{vkshader41},{glshader41},inputs41,0u,{},{}},
    {{vkshader42},{glshader42},{},0u,{},shaderTextures42},
    {{vkshader43},{glshader43},{},8u,uniforms43,shaderTextures43},
    {{vkshader44},{glshader44},{},4u,uniforms44,shaderTextures44},
    {{vkshader45},{glshader45},{},4u,uniforms45,shaderTextures45},
    {{vkshader46},{glshader46},{},0u,{},shaderTextures46},
    {{vkshader47},{glshader47},inputs47,16u,uniforms47,{}},
    {{vkshader48},{glshader48},{},4u,uniforms48,shaderTextures48},
    {{vkshader49},{glshader49},inputs49,16u,uniforms49,{}},
    {{vkshader50},{glshader50},{},0u,{},{}},
    {{vkshader51},{glshader51},inputs51,48u,uniforms51,{}},
    {{vkshader52},{glshader52},{},4u,uniforms52,shaderTextures52},
    {{vkshader53},{glshader53},inputs53,20u,uniforms53,{}},
    {{vkshader54},{glshader54},{},4u,uniforms54,shaderTextures54},
    {{vkshader55},{glshader55},{},4u,uniforms55,shaderTextures55},
    {{vkshader56},{glshader56},inputs56,56u,uniforms56,{}},
    {{vkshader57},{glshader57},{},0u,{},shaderTextures57},
    {{vkshader58},{glshader58},inputs58,16u,uniforms58,{}},
    {{vkshader59},{glshader59},{},0u,{},shaderTextures59},
    {{vkshader60},{glshader60},inputs60,0u,{},{}},
    {{vkshader61},{glshader61},{},28u,uniforms61,shaderTextures61},
    {{vkshader62},{glshader62},{},20u,uniforms62,shaderTextures62},
    {{vkshader63},{glshader63},{},8u,uniforms63,shaderTextures63},
    {{vkshader64},{glshader64},inputs64,60u,uniforms64,{}},
    {{vkshader65},{glshader65},{},0u,{},shaderTextures65},
    {{vkshader66},{glshader66},inputs66,76u,uniforms66,{}},
    {{vkshader67},{glshader67},{},4u,uniforms67,shaderTextures67},
    {{vkshader68},{glshader68},{},8u,uniforms68,shaderTextures68},
    {{vkshader69},{glshader69},{},8u,uniforms69,shaderTextures69},
    {{vkshader70},{glshader70},{},4u,uniforms70,shaderTextures70},
    {{vkshader71},{glshader71},{},4u,uniforms71,shaderTextures71},
    {{vkshader72},{glshader72},inputs72,328u,uniforms72,{}},
    {{vkshader73},{glshader73},{},0u,{},shaderTextures73},
    {{vkshader74},{glshader74},{},0u,{},shaderTextures74},
    {{vkshader75},{glshader75},inputs75,56u,uniforms75,{}},
    {{vkshader76},{glshader76},{},12u,uniforms76,shaderTextures76},
    {{vkshader77},{glshader77},inputs77,72u,uniforms77,{}},
    {{vkshader78},{glshader78},{},16u,uniforms78,shaderTextures78},
    {{vkshader79},{glshader79},{},20u,uniforms79,shaderTextures79},
    {{vkshader80},{glshader80},{},20u,uniforms80,shaderTextures80},
    {{vkshader81},{glshader81},{},16u,uniforms81,shaderTextures81},
    {{vkshader82},{glshader82},{},16u,uniforms82,shaderTextures82},
    {{vkshader83},{glshader83},inputs83,60u,uniforms83,{}},
    {{vkshader84},{glshader84},{},0u,{},shaderTextures84},
    {{vkshader85},{glshader85},inputs85,56u,uniforms85,{}},
    {{vkshader86},{glshader86},{},12u,uniforms86,shaderTextures86},
    {{vkshader87},{glshader87},inputs87,72u,uniforms87,{}},
    {{vkshader88},{glshader88},{},16u,uniforms88,shaderTextures88},
    {{vkshader89},{glshader89},{},20u,uniforms89,shaderTextures89},
    {{vkshader90},{glshader90},{},20u,uniforms90,shaderTextures90},
    {{vkshader91},{glshader91},{},16u,uniforms91,shaderTextures91},
    {{vkshader92},{glshader92},{},16u,uniforms92,shaderTextures92},
    {{vkshader93},{glshader93},inputs93,36u,uniforms93,{}},
    {{vkshader94},{glshader94},{},4u,uniforms94,shaderTextures94},
    {{vkshader95},{glshader95},inputs95,532u,uniforms95,{}},
    {{vkshader96},{glshader96},{},0u,{},{}},
    {{vkshader97},{glshader97},{},20u,uniforms97,{}},
    {{vkshader98},{glshader98},{},20u,uniforms98,{}},
    {{vkshader99},{glshader99},{},20u,uniforms99,{}},
    {{vkshader100},{glshader100},{},20u,uniforms100,{}},
    {{vkshader101},{glshader101},{},20u,uniforms101,{}},
    {{vkshader102},{glshader102},{},20u,uniforms102,{}},
    {{vkshader103},{glshader103},{},20u,uniforms103,{}},
    {{vkshader104},{glshader104},{},20u,uniforms104,{}},
    {{vkshader105},{glshader105},{},20u,uniforms105,{}},
    {{vkshader106},{glshader106},{},20u,uniforms106,{}},
    {{vkshader107},{glshader107},{},20u,uniforms107,{}},
    {{vkshader108},{glshader108},{},20u,uniforms108,{}},
    {{vkshader109},{glshader109},{},20u,uniforms109,{}},
    {{vkshader110},{glshader110},{},20u,uniforms110,{}},
    {{vkshader111},{glshader111},{},20u,uniforms111,{}},
    {{vkshader112},{glshader112},{},20u,uniforms112,{}},
    {{vkshader113},{glshader113},{},0u,{},{}},
    {{vkshader114},{glshader114},{},4u,{},{}},
    {{vkxboxSkyVertex},{glxboxSkyVertex},xboxSkyInputs,52u,xboxSkyVertexUniforms,{}},
    {{vkxboxSkyFragment},{glxboxSkyFragment},{},12u,xboxSkyFragmentUniforms,xboxSkyTextures},
    {{vkxboxTreesVertex},{glxboxTreesVertex},inputs56,80u,xboxTreesVertexUniforms,{}},
    {{vkxboxTreesFragment},{glxboxTreesFragment},{},4u,xboxTreesFragmentUniforms,shaderTextures57},
    {{vkxboxWorldShadowVertex},{glxboxWorldShadowVertex},inputs66,76u,uniforms66,{}},
    {{vkxboxWorldShadowFragment},{glxboxWorldShadowFragment},{},16u,xboxWorldFragmentUniforms,shaderTextures67},
    {{vkxboxHdrVertex},{glxboxHdrVertex},xboxHdrInputs,0u,{},{}},
    {{vkxboxHdrFragment},{glxboxHdrFragment},{},136u,{},xboxHdrTextures},
    {{vkxboxTreatmentVertex},{glxboxTreatmentVertex},xboxTreatmentInputs,0u,{},{}},
    {{vkxboxTreatmentFragment},{glxboxTreatmentFragment},{},32u,{},xboxTreatmentTextures},
    {{vkxboxWorldVertex},{glxboxWorldVertex},inputs66,208u,xboxWorldVertexFields,{}},
    {{vkxboxWorldFragment},{glxboxWorldFragment},{},160u,xboxWorldFragmentFields,xboxFullWorldTextures},
    {{vkxboxNormalVertex},{glxboxNormalVertex},inputs77,208u,xboxWorldVertexFields,{}},
    {{vkxboxNormalFragment},{glxboxNormalFragment},{},160u,xboxWorldFragmentFields,xboxNormalTextures},
    {{vkxboxRoadVertex},{glxboxRoadVertex},inputs77,208u,xboxWorldVertexFields,{}},
    {{vkxboxDryRoadFragment},{glxboxDryRoadFragment},{},160u,xboxWorldFragmentFields,xboxRoadDryTextures},
    {{vkxboxWetRoadFragment},{glxboxWetRoadFragment},{},160u,xboxWorldFragmentFields,xboxRoadTextures},
    {{vkxboxLowlodVertex},{glxboxLowlodVertex},inputs66,208u,xboxWorldVertexFields,{}},
    {{vkxboxNormalLowlodFragment},{glxboxNormalLowlodFragment},{},160u,xboxWorldFragmentFields,xboxNormalLowlodTextures},
    {{vkxboxRoadLowlodFragment},{glxboxRoadLowlodFragment},{},160u,xboxWorldFragmentFields,xboxRoadLowlodTextures},
    {{vkxboxAuxiliaryVertex},{glxboxAuxiliaryVertex},inputs77,208u,xboxWorldVertexFields,{}},
    {{vkxboxAuxiliaryFragment},{glxboxAuxiliaryFragment},{},160u,xboxWorldFragmentFields,xboxAuxiliaryTextures},
    {{vkxboxCarVertex},{glxboxCarVertex},inputs66,176u,xboxCarFields,{}},
    {{vkxboxCarFragment},{glxboxCarFragment},{},176u,xboxCarFields,xboxCarTextures},
    {{vkxboxCarNormalVertex},{glxboxCarNormalVertex},inputs66,176u,xboxCarFields,{}},
    {{vkxboxCarNormalFragment},{glxboxCarNormalFragment},{},176u,xboxCarFields,xboxCarNormalTextures},
    {{vkxboxCarLowlodVertex},{glxboxCarLowlodVertex},inputs66,176u,xboxCarFields,{}},
    {{vkxboxCarLowlodFragment},{glxboxCarLowlodFragment},{},176u,xboxCarFields,xboxCarLowlodTextures},
    {{vkxboxCarNormalLowlodVertex},{glxboxCarNormalLowlodVertex},inputs66,176u,xboxCarFields,{}},
    {{vkxboxCarNormalLowlodFragment},{glxboxCarNormalLowlodFragment},{},176u,xboxCarFields,xboxCarNormalLowlodTextures},
    {{vkxboxCarRvmVertex},{glxboxCarRvmVertex},inputs66,0u,{},{}},
    {{vkxboxCarRvmFragment},{glxboxCarRvmFragment},{},176u,xboxCarFields,xboxCarRvmTextures},
    {{vkxboxCarRvmNoCubeFragment},{glxboxCarRvmNoCubeFragment},{},176u,xboxCarFields,xboxCarRvmNoCubeTextures},
    {{vkxboxGlassVertex},{glxboxGlassVertex},inputs66,88u,xboxglassVertFields,{}},
    {{vkxboxGlassFragment},{glxboxGlassFragment},{},20u,xboxglassFragFields,xboxGlassTextures},
    {{vkxboxParticleVertex},{glxboxParticleVertex},xboxParticleInputs,36u,xboxparticlesVertFields,{}},
    {{vkxboxParticleFragment},{glxboxParticleFragment},{},20u,xboxparticlesFragFields,xboxParticleTextures},
    {{vkxboxParticleNoshadowFragment},{glxboxParticleNoshadowFragment},{},4u,xboxparticlesNoshadowFragFields,xboxParticleNoshadowTextures},
    {{vkxboxRainVertex},{glxboxRainVertex},xboxParticleInputs,0u,{},{}},
    {{vkxboxRainFragment},{glxboxRainFragment},{},8u,xboxrainFragFields,xboxRainTextures},
    {{vkxboxGrassVertex0},{glxboxGrassVertex0},xboxGrassInputs,96u,grassVFields,{}},
    {{vkxboxGrassVertex1},{glxboxGrassVertex1},xboxGrassInputs,96u,grassVFields,{}},
    {{vkxboxGrassVertex2},{glxboxGrassVertex2},xboxGrassInputs,96u,grassVFields,{}},
    {{vkxboxGrassVertex3},{glxboxGrassVertex3},xboxGrassInputs,96u,grassVFields,{}},
    {{vkxboxGrassVertex4},{glxboxGrassVertex4},xboxGrassInputs,96u,grassVFields,{}},
    {{vkxboxGrassTransitionVertex0},{glxboxGrassTransitionVertex0},xboxGrassTransitionInputs,96u,grassVFields,{}},
    {{vkxboxGrassTransitionVertex1},{glxboxGrassTransitionVertex1},xboxGrassTransitionInputs,96u,grassVFields,{}},
    {{vkxboxGrassTransitionVertex2},{glxboxGrassTransitionVertex2},xboxGrassTransitionInputs,96u,grassVFields,{}},
    {{vkxboxGrassTransitionVertex3},{glxboxGrassTransitionVertex3},xboxGrassTransitionInputs,96u,grassVFields,{}},
    {{vkxboxGrassTransitionVertex4},{glxboxGrassTransitionVertex4},xboxGrassTransitionInputs,96u,grassVFields,{}},
    {{vkxboxGrassFragment0},{glxboxGrassFragment0},{},56u,grassFFields,xboxGrassTextures},
    {{vkxboxGrassFragment1},{glxboxGrassFragment1},{},56u,grassFFields,xboxGrassTextures},
    {{vkxboxGrassFragment2},{glxboxGrassFragment2},{},56u,grassFFields,xboxGrassTextures},
    {{vkxboxGrassFragment3},{glxboxGrassFragment3},{},56u,grassFFields,xboxGrassTextures},
    {{vkxboxGrassFragment4},{glxboxGrassFragment4},{},56u,grassFFields,xboxGrassTextures},
    {{vkxboxGrassTransitionPlainFragment0},{glxboxGrassTransitionPlainFragment0},{},56u,grassFFields,xboxGrassFirstTextures},
    {{vkxboxGrassTransitionNormalFragment0},{glxboxGrassTransitionNormalFragment0},{},56u,grassFFields,xboxGrassFirstTextures},
    {{vkxboxGrassTransitionFragment1},{glxboxGrassTransitionFragment1},{},56u,grassFFields,xboxGrassMultiTextures},
    {{vkxboxGrassTransitionFragment2},{glxboxGrassTransitionFragment2},{},56u,grassFFields,xboxGrassMultiTextures},
    {{vkxboxGrassTransitionFragment3},{glxboxGrassTransitionFragment3},{},56u,grassFFields,xboxGrassMultiTextures},
    {{vkxboxGrassTransitionFragment4},{glxboxGrassTransitionFragment4},{},56u,grassFFields,xboxGrassMultiTextures},
    {{vkxboxWaterVertex},{glxboxWaterVertex},xboxWaterInputs,64u,waterVFields,{}},
    {{vkxboxWaterFragment},{glxboxWaterFragment},{},16u,waterFFields,xboxWaterTextures},
    {{vkxboxStandardVertex},{glxboxStandardVertex},xboxStandardInputs,24u,standardVFields,{}},
    {{vkxboxStandardFragment},{glxboxStandardFragment},{},8u,standardFFields,xboxStandardTextures},
    {{vkxboxBoneVertex},{glxboxBoneVertex},xboxBoneInputs,356u,boneVFields,{}},
    {{vkxboxBoneFragment},{glxboxBoneFragment},{},8u,boneFFields,xboxBoneTextures},
    {{vkxboxDepthVertex},{glxboxDepthVertex},xboxPositionInputs,16u,depthVFields,{}},
    {{vkxboxDepthFragment},{glxboxDepthFragment},{},0u,{},{}},
    {{vkxboxVertexColourVertex},{glxboxVertexColourVertex},xboxPositionColourInputs,16u,depthVFields,{}},
    {{vkxboxVertexColourFragment},{glxboxVertexColourFragment},{},0u,{},{}},
    {{vkxboxDepthUvVertex},{glxboxDepthUvVertex},xboxPositionUvInputs,16u,depthVFields,{}},
    {{vkxboxWhiteFragment},{glxboxWhiteFragment},{},0u,{},{}},
    {{vkxboxShadowAlphaFragment},{glxboxShadowAlphaFragment},{},16u,depthFFields,xboxDepthAlphaTextures},
    {{vkxboxWhiteAlphaFragment},{glxboxWhiteAlphaFragment},{},16u,depthFFields,xboxDepthAlphaTextures},
    {{vkxboxTexelDensityFragment},{glxboxTexelDensityFragment},{},16u,depthFFields,{}},
    {{vkxboxDebugVertex},{glxboxDebugVertex},xboxPositionUvInputs,0u,{},{}},
    {{vkxboxDebugRgbaFragment},{glxboxDebugRgbaFragment},{},0u,{},xboxDebugDiffuseTextures},
    {{vkxboxDebugAlphaFragment},{glxboxDebugAlphaFragment},{},0u,{},xboxDebugDiffuseTextures},
    {{vkxboxDebug1dFragment},{glxboxDebug1dFragment},{},0u,{},xboxDebugOneDTextures},
    {{vkxboxDebugFp32Fragment},{glxboxDebugFp32Fragment},{},0u,{},xboxDebugDiffuseTextures},
    {{vkxboxDebugMultiplyFragment},{glxboxDebugMultiplyFragment},{},0u,{},xboxDebugMultiplyTextures},
    {{vkxboxDebugWhiteHalfAlphaFragment},{glxboxDebugWhiteHalfAlphaFragment},{},0u,{},{}},
    {{vkxboxDebugPixelDoubleFragment},{glxboxDebugPixelDoubleFragment},{},4u,debugFFields,xboxDebugMiscTextures},
    {{vkxboxVolumeVertex},{glxboxVolumeVertex},xboxPositionInputs,24u,volumeVFields,{}},
    {{vkxboxStencilDebugVertex},{glxboxStencilDebugVertex},xboxPositionInputs,0u,{},{}},
    {{vkxboxShadowMeshVertex},{glxboxShadowMeshVertex},xboxPositionInputs,16u,depthVFields,{}},
    {{vkxboxShadowMeshFragment},{glxboxShadowMeshFragment},{},4u,meshFFields,{}},
    {{vkxboxShadowScreenVertex},{glxboxShadowScreenVertex},xboxPositionInputs,0u,{},{}},
    {{vkxboxShadowScreenFragment},{glxboxShadowScreenFragment},{},4u,screenShadowFFields,{}},
    {{vkxboxSkyTagFragment},{glxboxSkyTagFragment},{},4u,skyTagFFields,{}},
    {{vkxboxBoneDepthVertex},{glxboxBoneDepthVertex},xboxBoneDepthInputs,272u,boneDepthVFields,{}},
    {{vkxboxWorldPrelitVertex},{glxboxWorldPrelitVertex},xboxWorldPrelitInputs,24u,standardVFields,{}},
    {{vkxboxWorldPrelitFragment},{glxboxWorldPrelitFragment},{},8u,standardFFields,xboxWorldPrelitTextures},
};
}
std::span<const MaterialDesc> Materials(){return materials;}
std::span<const MaterialDesc> XboxMaterials(){return xboxMaterials;}
std::span<const XboxMaterialSource> XboxMaterialSources(){return xboxMaterialSources;}
const MaterialDesc* PreparedXboxMaterialDesc(const MaterialDesc* baseline) {
    for (unsigned index=0;index<std::size(materials);++index) {
        if (&materials[index] != baseline) continue;
        if (xboxMaterialSources[index].origin == XboxMaterialOrigin::Inherited) return baseline;
        if (xboxMaterialSources[index].origin == XboxMaterialOrigin::TreatmentGraph) return nullptr;
        for (const auto& owner : xboxMaterials)
            if (owner.name == baseline->name) return &owner;
        return nullptr;
    }
    return nullptr;
}
std::span<const Shader> Shaders(){return shaders;}
std::span<const Shader> XboxShaders(){return std::span{shaders}.subspan(115u);}
std::span<const TechniqueDesc> XboxTechniques(){return xboxTechniques;}
const Shader* PreparedXboxShader(unsigned index) {
    if (index>=std::size(shaders)) return nullptr;
    if (index>=115u) return &shaders[index];
    // Engine immediate geometry and display gamma are independent of FX owners.
    // RequestGraphicsProfile and PrepareDraw use these exact shared programs.
    if (index==ImmediateVertex() || index==ImmediateFragment() ||
        index==GammaVertex() || index==GammaFragment()) return &shaders[index];
    // Shared PC code is admitted only through an owner explicitly left stock
    // by the supplied pack's load table. Replacement passes use new indices.
    for (unsigned owner=0;owner<std::size(materials);++owner)
        if (xboxMaterialSources[owner].origin==XboxMaterialOrigin::Inherited)
            for (const auto& technique:materials[owner].techniques)
                for (const auto& pass:technique.passes)
                    if (pass.vertexShader==index || pass.fragmentShader==index) return &shaders[index];
    return nullptr;
}
const Shader* ProfileShader(unsigned index, GraphicsProfile profile) {
    if (profile == GraphicsProfile::Xbox360) return PreparedXboxShader(index);
    // PC and Enhanced retain only their original catalog indices.
    if (index >= 115u) return nullptr;
    return &shaders[index];
}
const TechniqueDesc* PreparedXboxDepthTechnique(XboxDepthPhase phase) {
    switch (phase) {
    case XboxDepthPhase::PrePass: return &xboxSharedTechniques[0];
    case XboxDepthPhase::ShadowOpaque: return &xboxSharedTechniques[2];
    case XboxDepthPhase::ShadowAlpha: return &xboxSharedTechniques[3];
    }
    return nullptr;
}
const TechniqueDesc* PreparedXboxExclusiveDepthTechnique(const MaterialDesc* material) {
    // ASI 100324a2..100325d8 prefers RenderLightAlphaTex (+4c), then ZPrePass
    // (+58). Only these supplied owners have the corresponding source include.
    for(const auto& owner:xboxMaterials) {
        if(&owner!=material) continue;
        if(owner.name=="WaterSeaShader" || owner.name=="watersea")
            return PreparedXboxDepthTechnique(XboxDepthPhase::PrePass);
        if(owner.name=="GrassNormalMap" || owner.name=="Grass" || owner.name=="grass" ||
           owner.name=="CarNormalMap" || owner.name=="carnormalmap")
            return PreparedXboxDepthTechnique(XboxDepthPhase::ShadowAlpha);
        return nullptr;
    }
    return nullptr;
}
const TechniqueDesc* PreparedXboxMaterialDepthTechnique(const MaterialDesc* baseline) {
    // Ordinary phase selection follows the authored FX include, not a PC
    // semantic helper or a guessed slot number. The ASI loop tries AlphaTex
    // before ZPrePass; worldbone supplies its separate skinned light pass.
    for(unsigned index=0;index<std::size(materials);++index) {
        if(&materials[index]!=baseline) continue;
        const auto& source=xboxMaterialSources[index];
        if(source.origin!=XboxMaterialOrigin::Replacement) return nullptr;
        const auto file=source.sourceFile;
        if(file=="car.fx" || file=="glassreflectshader.fx" || file=="world.fx" ||
           file=="worldnormalmap.fx" || file=="trees.fx" || file=="worldreflect.fx")
            return PreparedXboxDepthTechnique(XboxDepthPhase::ShadowAlpha);
        if(file=="standard.fx" || file=="sky.fx" || file=="particles.fx")
            return PreparedXboxDepthTechnique(XboxDepthPhase::PrePass);
        if(file=="worldbone.fx") return &xboxOwnerworldboneTechniques[1];
        return nullptr;
    }
    return nullptr;
}
const TechniqueDesc* PreparedXboxTechnique(const TechniqueDesc* baseline) {
    if (!baseline) return nullptr;
    // Identity belongs to the PC owner. Names such as world/standard/lowlod
    // are repeated across effects and must never select another owner's pass.
    const auto from = [baseline](std::span<const TechniqueDesc> owner) {
        for (const auto& technique : owner) if (&technique == baseline) return true;
        return false;
    };
    // These are our semantic depth objects, not Water/Grass/CarNormalMap/DebugPoly.
    // Their original pass bodies distinguish opaque output from the alpha texkill.
    if (from(material2techniques) || from(material7techniques) || from(material27techniques))
        return PreparedXboxDepthTechnique(XboxDepthPhase::ShadowOpaque);
    if (from(material19techniques) || from(material23techniques))
        return PreparedXboxDepthTechnique(XboxDepthPhase::ShadowAlpha);
    for (unsigned owner=0;owner<std::size(materials);++owner)
        if (xboxMaterialSources[owner].origin==XboxMaterialOrigin::Inherited && from(materials[owner].techniques)) return baseline;
    if (from(material4techniques)) return &xboxOwnerfeMaskTechniques[0];
    if (from(material29techniques)) return &xboxOwnerworldprelitTechniques[0];
    if (from(material25techniques)) return &xboxOwnerworldTechniques[0];
    if (from(material28techniques)) return &xboxOwnerworldnormalmapTechniques[0];
    if (from(material0techniques)) return &xboxOwnercarTechniques[0];
    if (from(material3techniques)) return &xboxOwnerfeTechniques[0];
    if (from(material6techniques)) return &xboxOwnerglossywindowTechniques[0];
    if (from(material9techniques))
        return &xboxOwnerparticlesTechniques[baseline->shadowQuality > 0 ? 0 : 1];
    if (from(material17techniques)) return &xboxOwnerskyboxTechniques[0];
    if (from(material18techniques)) return &xboxOwnertreeTechniques[0];
    if (from(material21techniques)) return &xboxOwnerworldTechniques[0];
    if (from(material22techniques)) return &xboxOwnerworldboneTechniques[0];
    if (from(material26techniques)) {
        if (baseline->name == "worldnormalmap_2_0") return &xboxOwnerworldnormalmapTechniques[0];
        if (baseline->name == "worldnormalmap_1_1") return &xboxOwnerworldnormalmapTechniques[1];
        if (baseline->name == "world_fixed") return &xboxOwnerworldnormalmapTechniques[0];
    }
    if (from(material30techniques)) {
        if (baseline->name == "worldnormalmap_2_0") return &xboxOwnerworldreflectTechniques[0];
        if (baseline->name == "world_reflect_noshadow_2_0" || baseline->name == "world_reflect_shadowhw_2_0" || baseline->name == "world_reflect_shadow_2_0") return &xboxOwnerworldreflectTechniques[1];
        if (baseline->name == "worldnormalmap_1_1") return &xboxOwnerworldreflectTechniques[2];
        if (baseline->name == "world_fixed") return &xboxOwnerworldreflectTechniques[0];
    }
    return nullptr;
}
const TechniqueDesc* ProfileTechnique(const TechniqueDesc* baseline, GraphicsProfile profile) {
    if (profile == GraphicsProfile::Xbox360) return PreparedXboxTechnique(baseline);
    return baseline;
}
std::span<const std::uint32_t> XboxExposureCode(unsigned index) {
    const std::span<const std::uint32_t> code[]{vkExposureLanes,vkExposureReduce,vkExposureAdapt,
        vkExposureHdr,vkExposureTreatment};
    return index<std::size(code)?code[index]:std::span<const std::uint32_t>{};
}
std::span<const std::uint32_t> XboxParticleCode(XboxParticleModule module) {
    switch (module) {
    case XboxParticleModule::Vertex: return vkxboxParticleVertex;
    case XboxParticleModule::Fragment: return vkxboxParticleFragment;
    case XboxParticleModule::Alpha0Fragment: return vkxboxParticleAlpha0Fragment;
    }
    return {};
}
unsigned GammaVertex(){return 113u;}
unsigned GammaFragment(){return 114u;}
unsigned ImmediateVertex(){return 95u;}
unsigned ImmediateFragment(){return 96u;}
} // namespace nfs::platform::render::assets
