#include "game/frontend/engine/native_garage_platform.h"

#include "game/frontend/garage/car_display_pose.h"
#include "game/math/vectors/vector_transform.h"
#include "game/render/resources/texture_archive.h"
#include "platform/render/materials.h"

#include "game/attrib/images/native_attribute_image.h"
#include "game/attrib/images/native_attribute_access.h"
#include "platform/render/math.h"

#include <algorithm>
#include <bit>
#include <cmath>

namespace nfs::frontend::native {
bool PublishNativeGaragePlatformSurface(platform::render::Material* material,
                                        const render::TextureAsset& texture) {
    // Publish_6c68b0 reads this state from the diffuse TextureInfo, rather
    // than inferring it from a geometry flag or a light-material opacity.
    unsigned source = 4, destination = 5; // D3D SRCALPHA / INVSRCALPHA decoded.
    switch (texture.blendType) {
    case 2: destination = 1; break;
    case 3: source = 0; destination = 3; break;
    case 5: source = 6; destination = 7; break;
    case 6: source = 6; destination = 1; break;
    default: break;
    }
    const unsigned state[]{unsigned(texture.alphaTest == 1), texture.alphaTest == 1 ? 95u : 0u,
                           unsigned(texture.blendType != 0), source, destination};
    if (auto* parameter = platform::render::FindMaterialParameter(material, "BlendState"))
        platform::render::MaterialSetIntArray(material, parameter, state, 5);
    for (const auto axis : {0u, 1u}) {
        if (auto* parameter = platform::render::FindMaterialParameter(material, axis == 0 ? "BaseAddressU" : "BaseAddressV"))
            platform::render::MaterialSetInt(material, parameter, unsigned((texture.addressMode & (1u << axis))
                ? platform::render::gpu::AddressMode::Repeat : platform::render::gpu::AddressMode::Clamp));
    }
    return texture.blendType != 0;
}

std::array<float, 16> NativeGaragePlatformTransform(unsigned garageType) {
    // Spawn_7A2200 constructs the placement from identity for every backdrop.
    std::array<float, 16> transform{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    math::eRotateZ(transform.data(), transform.data(), GarageHeadingAngle(garageType));
    transform[13] = garageType == 5 ? 0.075f : 0.0f;
    return transform;
}

std::array<float, 16> NativeGarageReflectedBody(const std::array<float, 16>& body,
                                              float reach) {
    // FrontendSceneRenderer::OffsetReflectedCar (750A5A): negate the
    // body's Z basis, then offset its placement by ecar+F4 along that basis.
    // data_009053C0/C4 are zero; data_009053C8 supplies the -0.35 Z bias.
    auto reflected = body;
    reflected[14] = float(double(body[14]) - 0.35f);
    for (unsigned axis = 0; axis < 3; ++axis) reflected[8 + axis] = -body[8 + axis];
    reflected[12] = float(double(body[12]) + double(reflected[8]) * reach);
    reflected[13] = float(double(body[13]) + float(double(reflected[9]) * reach));
    reflected[14] = float(double(reflected[14]) + float(double(reflected[10]) * reach));
    return reflected;
}

}

namespace nfs::frontend::native {
bool NativeGaragePlatformLighting::Load(const attrib::NativeAttributeImage& image,
        unsigned owner, unsigned key, std::string& error) {
    const auto* record=image.Find(owner,key);
    if(!record || !image.Range(record->base,0x64)) {
        error="missing garage sky lighting collection"; return false;
    }
    collectionKey=key;
    // 768EE0 maps base+10 to sky+20 (diffuse), base+20 to sky+30
    // (ambient), and base+00 to sky+40 (specular). 6D71F0 publishes
    // those named shader parameters; the menu selects blend key zero.
    for(unsigned i=0;i<4;++i) {
        diffuse[i]=std::bit_cast<float>(image.Word(record->base+0x10+i*4));
        ambient[i]=std::bit_cast<float>(image.Word(record->base+0x20+i*4));
        specular[i]=std::bit_cast<float>(image.Word(record->base+i*4));
    }
    diffuse[3]=1; // ConstructTuning_770d70; the blend writes RGB only.
    ambient[3]=4; // PublishBlendedSkyState_769580 final store at sky+3c.
    // Resolve inherited optional attributes through the same bounded reader
    // as the native world environment. Its image is needed only during Load.
    attrib::NativeAttributeAccess attributes;
    attributes.image=image;
    const attrib::EnvironmentAttributes services{&attributes,
        [](void* context,const void* collection,unsigned offset) {
            const auto& image=static_cast<attrib::NativeAttributeAccess*>(context)->image;
            const auto base=static_cast<const attrib::NativeAttributeImage::Collection*>(collection)->base;
            return reinterpret_cast<const float*>(image.bytes.data()+base+offset);
        },
        [](void* context,const void* collection,unsigned key,unsigned size) {
            const auto& attributes=*static_cast<attrib::NativeAttributeAccess*>(context);
            const auto at=attributes.Value(*static_cast<const attrib::NativeAttributeImage::Collection*>(collection),key);
            static const float zero[4]{};
            return attributes.image.Range(at,size)?reinterpret_cast<const float*>(attributes.image.bytes.data()+at):zero;
        }};
    alignas(16) float sky[40]{};
    // The fixed garage endpoint uses the ordinary 768EE0 sky-field mapping.
    attrib::BlendSkyStates(sky,0,record,record,services);
    // Blend output +40 becomes sky owner +60, read by 6C7758 for cars.
    carSpecularScale_=sky[16];
    attrib::FogOverride overrides{};
    std::copy_n(sky+20,4,overrides.low);
    std::copy_n(sky+24,4,overrides.high);
    overrides.lowScale=sky[28];overrides.highScale=sky[29];
    overrides.phaseTail=std::bit_cast<unsigned>(sky[30]);
    overrides.phase=sky[31];overrides.byValue=std::bit_cast<unsigned>(sky[32]);
    const attrib::FogConstantServices fogServices{services,
        [](void* context,unsigned key)->void* {
            for(auto& collection:static_cast<attrib::NativeAttributeAccess*>(context)->image.collections)
                if(collection.key==key)return &collection;
            return nullptr;
        },[](void*,void*){},[](void*,unsigned,const float*){},[](void*,unsigned,unsigned){}};
    const float fixed[4]{};
    // PublishFogConstants_6D6CF0 and data_00901938/3C supply these bounds.
    attrib::PublishFogConstants(fog_,&overrides,0.0001f,0.01f,fixed,fogServices);
    Advance(0);
    return true;
}


void NativeGaragePlatformLighting::Advance(float seconds) {
    direction=render::AdvanceNativeSkyPhase(seconds,.35f,phase_,travel_).direction;
}

void NativeGaragePlatformLighting::Publish(platform::render::Material* material,
                                           const float* world) const {
    const auto vector=[&](const char* name,const float* value) {
        if(auto* p=platform::render::FindMaterialParameter(material,name))
            platform::render::MaterialSetVector(material,p,value);
    };
    float colour[4];
    for(unsigned i=0;i<3;++i) colour[i]=std::min(ambient[i],1.0f);
    colour[3]=ambient[3]; vector("AmbientColour",colour);
    for(unsigned i=0;i<3;++i) colour[i]=std::min(diffuse[i],1.0f);
    colour[3]=diffuse[3]; vector("DiffuseColour",colour);
    vector("SpecularColour",specular.data());
    // PublishSceneEnvironmentAndShadow (6D71F0) supplies data_008FADC0,
    // binary32 11, to SPECULARPOWER for the world shader families.
    if(auto* p=platform::render::FindMaterialParameter(material,"SpecularPower"))
        platform::render::MaterialSetFloat(material,p,11.0f);
    vector("Fog_Br_Plus_Bm",fog_.sums);
    vector("Fog_One_Over_BrBm",fog_.reciprocals);
    vector("Fog_Const_1",fog_.scaledLow);
    vector("Fog_Const_2",fog_.scaledHigh);
    vector("Fog_Const_3",fog_.phase);
    if(auto* p=platform::render::FindMaterialParameter(material,"FogValue"))
        platform::render::MaterialSetFloat(material,p,1.0f);
    if(auto* p=platform::render::FindMaterialParameter(material,"DoFog"))
        platform::render::MaterialSetInt(material,p,fog_.enabled);
    // FrameMatrices::PublishCameraVectors_6ce190 uses sky+180 with w=0,
    // the inverse world transform, and normalization (no direction negation).
    float inverse[16],local[4];
    platform::render::MatrixInverse(inverse,nullptr,world);
    platform::render::Vec4Transform(local,direction.data(),inverse);
    const float length=std::sqrt(local[0]*local[0]+local[1]*local[1]+local[2]*local[2]);
    for(unsigned i=0;i<3;++i) local[i]/=length;
    vector("LocalLightVec",local);
}
}
