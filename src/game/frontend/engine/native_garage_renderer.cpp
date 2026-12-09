#include <chrono>
#include "platform/game_directory.h"
#include "game/frontend/engine/native_garage_renderer.h"
#include "game/time/native_real_time.h"
#include "game/car/render/native_vehicle_texture_keys.h"
#include "game/frontend/engine/native_garage_platform.h"

#include "core/hash.h"
#include "core/log.h"
#include "core/config.h"
#include "game/attrib/images/native_attribute_image.h"
#include "game/camera/movers/damped_pose_camera_mover.h"
#include "game/car/parts/native_car_part_resolver.h"
#include "game/car/render/native_vehicle_skin.h"
#include "game/car/render/native_vehicle_decals.h"
#include "game/frontend/flow/native_frontend_background.h"
#include "game/frontend/garage/car_display_pose.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/vectors/vector_arithmetic.h"
#include "game/file/archives/resource_bundle.h"
#include "game/render/lighting/directional_lights.h"
#include "game/render/lighting/native_vehicle_instance_lights.h"
#include "game/render/lighting/material_constants.h"
#include "game/render/lighting/xbox360_light_materials.h"
#include "game/render/postprocess/native_xbox_visual_treatment.h"
#include "game/render/scene/native_race_environment.h"
#include "game/render/lighting/shadow_depth_native.h"
#include "game/render/particles/native_pc_world_emitters.h"
#include "game/render/resources/texture_archive.h"
#include "game/render/scene/scene_view.h"
#include "game/render/scene/view_projection.h"
#include "platform/native_frontend_window.h"
#include "platform/native_video_settings.h"
#include "platform/render.h"
#include "platform/render/materials.h"
#include "platform/render/native.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <optional>
#include <sstream>
#include <unordered_map>
#include <utility>
#include <vector>

namespace nfs::camera { void* InvertRigidTransform_6bde60(void*,const void*); }

namespace nfs::frontend::native {
namespace {
namespace gpu = platform::render::gpu;
namespace graphics = platform::render;
using Matrix = std::array<float, 16>;
using Bytes = std::span<const std::uint8_t>;
const Matrix identity{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
constexpr Matrix sceneryToDriving{0,0,1,0,-1,0,0,0,0,1,0,0,0,0,0,1};
constexpr Matrix drivingToScenery{0,-1,0,0,0,0,1,0,1,0,0,0,0,0,0,1};
unsigned Word(const void* source) { unsigned result; std::memcpy(&result,source,4); return result; }
float Float(const void* source) { return std::bit_cast<float>(Word(source)); }
bool Fail(std::string& error, std::string message) { error=std::move(message); return false; }
unsigned TextureKey(std::string_view text) {
    // bStringHash (460BF0), distinct from the VLT Jenkins attribute hash.
    unsigned key=0xffffffffu;
    for(unsigned char c:text) key=key*33u+c;
    return key;
}
Matrix Product(const Matrix& a,const Matrix& b) {
    Matrix result; graphics::MatrixMultiply(result.data(),a.data(),b.data()); return result;
}
void MatrixParameter(graphics::Material* m,const char* name,const void* value) {
    if(auto* p=graphics::FindMaterialParameter(m,name)) graphics::MaterialSetMatrix(m,p,value);
}
void VectorParameter(graphics::Material* m,const char* name,const float* value) {
    if(auto* p=graphics::FindMaterialParameter(m,name)) graphics::MaterialSetVector(m,p,value);
}
void IntParameter(graphics::Material* m,const char* name,unsigned value) {
    if(auto* p=graphics::FindMaterialParameter(m,name)) graphics::MaterialSetInt(m,p,value);
}
void FloatParameter(graphics::Material* m,const char* name,float value) {
    if(auto* p=graphics::FindMaterialParameter(m,name)) graphics::MaterialSetFloat(m,p,value);
}
void TextureParameter(graphics::Material* m,const char* name,void* image) {
    if(auto* p=graphics::FindMaterialParameter(m,name)) graphics::MaterialSetTexture(m,p,image);
}

// Declaration schema from ShaderCatalog (6C5760), independent of its i686
// pointer-bearing owner. Geometry bytes are submitted without repacking.
struct Format { const char* material; unsigned stride; bool normalMap; bool skinned=false; };
Format MeshFormat(unsigned index) {
    switch(index) {
    case 0:return {"world",36,false};
    case 1:return {"worldreflect",60,true};
    case 2:return {"worldbone",60,false,true};
    case 3:return {"worldnormalmap",60,true};
    case 4:return {"car",36,false};
    case 5:return {"glossywindow",36,false};
    case 6:return {"tree",36,false};
    case 8:return {"worldnofog",36,false};
    case 17:return {"worldprelit",24,false};
    case 30:return {"worldnormalmapnofog",60,true};
    default:return {};
    }
}
struct GpuObject {
    void* value=nullptr;
    ~GpuObject() { if(value) graphics::ReleaseObject(value); }
    GpuObject()=default;
    GpuObject(GpuObject&& other) noexcept:value(std::exchange(other.value,nullptr)) {}
    GpuObject& operator=(GpuObject&& other) noexcept {
        if(value) graphics::ReleaseObject(value);
        value=std::exchange(other.value,nullptr); return *this;
    }
};
bool Buffer(void* device,const void* bytes,std::size_t size,GpuObject& result) {
    if(!size || size>std::numeric_limits<unsigned>::max() ||
       graphics::CreateBuffer(device,unsigned(size),false,&result.value)<0) return false;
    void* destination=nullptr;
    if(graphics::MapBuffer(result.value,0,unsigned(size),&destination,graphics::MapAccess::Write)<0) return false;
    std::memcpy(destination,bytes,size);
    return graphics::UnlockBuffer(result.value)>=0;
}
GpuObject Declaration(void* device,Format format) {
    std::vector<graphics::VertexElement> elements;
    unsigned offset=0;
    auto add=[&](unsigned components,unsigned semantic,unsigned index=0,bool colour=false) {
        gpu::VertexAttribute attribute{0,offset,unsigned(elements.size()),components,
            colour?gpu::VertexAttribute::Type::Byte:gpu::VertexAttribute::Type::Float,colour,colour};
        elements.push_back({attribute,semantic,index}); offset+=colour?4:components*4;
    };
    add(3,0);
    if(format.stride!=24) add(3,3);
    add(4,10,0,true); add(2,5);
    if(format.normalMap) { add(2,5,1); add(4,6); }
    if(format.skinned) { add(3,1); add(3,2); }
    GpuObject result;
    graphics::CreateVertexDeclaration(device,elements,&result.value); return result;
}
struct LightingRecord:std::array<std::uint8_t,0xa8> {unsigned validBytes=0;};
using LightingMap=std::unordered_map<unsigned,LightingRecord>;
using MaterialAlphaMap=std::unordered_map<unsigned,std::array<unsigned,2>>;
bool MaterialChunks(Bytes bytes,std::size_t offset,LightingMap& materials,std::string& error,const MaterialAlphaMap* alpha) {
    while(!bytes.empty()) {
        if(bytes.size()<8 || Word(bytes.data()+4)>bytes.size()-8) return Fail(error,"truncated garage material chunk");
        const unsigned kind=Word(bytes.data()),length=Word(bytes.data()+4);
        const auto payload=bytes.subspan(8,length);
        if(kind==0x00135200u) {
            // 501A10 receives chunk+8 directly; unlike solids this record has
            // no alignment padding (the serialized object is 0xa8 bytes).
            if(payload.size()<0xa0) return Fail(error,"truncated garage light material");
            LightingRecord record{};
            record.validBytes=std::min<std::size_t>(payload.size(),record.size());
            std::copy_n(payload.data(),record.validBytes,record.data());
            // LightMaterial::Update (6BE1B0) precedes material registration.
            if(alpha) {
                const auto found=alpha->find(Word(record.data()+0xc));
                if(found!=alpha->end())std::memcpy(record.data()+0x50,found->second.data(),8);
            }
            materials[Word(record.data()+0xc)]=record;
        } else if(kind==0x80135000u || kind==0x80135100u) {
            if(!MaterialChunks(payload,offset+8,materials,error,alpha)) return false;
        }
        bytes=bytes.subspan(length+8); offset+=length+8;
    }
    return true;
}
// SwitchCarRenderSkin755E60 publishes the selected/composite skin for
// accessory aliases too. The resource names stay in the external manifest.
bool BindSkinAliases(unsigned skinKey,std::unordered_map<unsigned,unsigned>& aliases,std::string& error) {
    if(!skinKey)return true;
    std::ifstream manifest(platform::BundledAssetPath("manifests/garage-scene.txt"));
    if(!manifest)return Fail(error,"cannot open vehicle skin aliases");
    std::string line;
    while(std::getline(manifest,line)) {
        std::istringstream row(line);std::string kind,name;
        if(!(row>>kind)||kind!="vehicle-skin-alias")continue;
        if(!(row>>name))return Fail(error,"invalid vehicle skin alias");
        aliases[TextureKey(name)]=skinKey;
    }
    return true;
}
bool LoadMaterials(const std::filesystem::path& path,LightingMap& materials,std::string& error,const MaterialAlphaMap* alpha=nullptr) {
    file::ResourceBundle bundle;
    return bundle.Read(path,error) && MaterialChunks(bundle.Bytes(),0,materials,error,alpha);
}
struct MaterialPublication {
    graphics::Material* material;
    int format;
    unsigned char program=1;
    void* device=nullptr;
    bool xbox=false;
    float specularScale=1;
};
struct StockPose final:CarDisplayPoseRuntime {
    std::array<unsigned,20> rows{};
    std::array<float,2> axleDeltas{};
    int garageType=1;
    float zero=0;
    bool RigFieldAddressValid() override {return true;}
    CarDisplayPosePartFrame ReadPartFrame() override {return {this,rows.data()};}
    const float* FindPartDelta(CarDisplayPosePartFrame,int axle) override {
        return axle>=0 && axle<2 ? &axleDeltas[axle] : nullptr;
    }
    const float* DefaultPartDelta() override {return &zero;}
    int ReadMode() override {return garageType;}
    void NotifyPlacement(const CarDisplayPoseWord*) override {}
};
bool ReadAxleDeltas(const attrib::NativeAttributeImage& image,
        const attrib::NativeAttributeImage::Collection& initial,
        std::array<float,2>& deltas,std::string& error) {
    // 737AD0 adds ecar attribute 8D5BEB72[axle] to the authored corner Z.
    // Follow CollectionRecord/Array and image relocations, never a host pointer
    // or an assumed offset into this particular vehicle's binary data.
    const auto* collection=&initial;
    for(std::size_t depth=0;collection && depth<image.collections.size();++depth) {
        const auto header=collection->header;
        const auto count=image.Word(header+0x14),keys=image.Word(header+0x18);
        const auto records=header+0x20+std::size_t(keys)*4;
        if(!image.Range(records,std::size_t(count)*12)) return Fail(error,"truncated garage axle attributes");
        for(unsigned n=0;n<count;++n) {
            const auto record=records+n*12;
            if(image.Word(record)!=0x8d5beb72u) continue;
            const auto flags=(image.Word(record+8)>>16)&255u;
            if((flags&2u)==0) return Fail(error,"garage axle offset attribute is not an array");
            const auto array=(flags&0x10u) ? collection->base+image.Word(record+4) : image.Pointer(record+4);
            if(!image.Range(array,8)) return Fail(error,"truncated garage axle offset array");
            const unsigned size=image.Word(array+4)&65535u,count=image.Word(array)>>16;
            const auto data=array+8+((image.Word(array+4)&0x80000000u)?8:0);
            if(size!=4 || count<2 || !image.Range(data,8)) return Fail(error,"invalid garage axle offset array");
            for(unsigned axle=0;axle<2;++axle) deltas[axle]=std::bit_cast<float>(image.Word(data+axle*4));
            return true;
        }
        collection=collection->parent ? image.Find(collection->owner,collection->parent) : nullptr;
    }
    // DefaultValuePtr(4) supplies zero for a missing optional attribute.
    deltas.fill(0);
    return true;
}
struct InitialRide {
    std::array<unsigned,139> parts{};
    std::string model;
};
bool ReadInitialRide(InitialRide& ride,std::string& error) {
    std::ifstream manifest(::nfs::platform::BundledAssetPath("manifests/initial-cars.txt"));
    if(!manifest) return Fail(error,"cannot open initial-cars.txt for garage ride");
    std::vector<std::filesystem::path> bundles;
    std::string line,career;
    while(std::getline(manifest,line)) {
        std::istringstream row(line);std::string kind,path;row>>kind>>path;
        if(kind=="bundle") bundles.emplace_back(path);
        else if(kind=="career") career=path;
    }
    for(const auto& path:bundles) {
        file::ResourceBundle bundle;
        if(!bundle.Read(path,error)) return false;
        bool found=false;
        if(!bundle.Visit([&](unsigned id,Bytes data) {
            if(id!=0x30220u) return true;
            if(data.size()%0x290) return Fail(error,"invalid garage preset table");
            for(std::size_t p=0;p<data.size();p+=0x290) {
                const char* name=reinterpret_cast<const char*>(data.data()+p+0x28);
                if(std::string_view(name,std::find(name,name+32,'\0')-name)!=career) continue;
                const char* model=reinterpret_cast<const char*>(data.data()+p+8);
                ride.model.assign(model,std::find(model,model+32,'\0'));
                for(unsigned n=0;n<ride.parts.size();++n) ride.parts[n]=Word(data.data()+p+0x60+n*4);
                found=true;
            }
            return true;
        },error)) return false;
        if(found) return true;
    }
    return Fail(error,"missing initial garage career preset");
}
void MaterialVector(void* context,render::MaterialLightingParameter parameter,const float* value) {
    using P=render::MaterialLightingParameter;
    const char* name=nullptr;
    switch(parameter) {
    case P::DiffuseMinimum:name="DiffuseMin";break;
    case P::DiffuseRange:name="DiffuseRange";break;
    case P::SpecularMinimum:name="SpecularMin";break;
    case P::SpecularRange:name="SpecularRange";break;
    case P::EnvironmentMinimum:name="EnvmapMin";break;
    case P::EnvironmentRange:name="EnvmapRange";break;
    default:break;
    }
    if(name) VectorParameter(static_cast<MaterialPublication*>(context)->material,name,value);
}
void MaterialScalar(void* context,render::MaterialLightingParameter parameter,float value) {
    FloatParameter(static_cast<MaterialPublication*>(context)->material,
        parameter==render::MaterialLightingParameter::SpecularPower?"SpecularPower":"EnvmapPower",value);
}
} // namespace

struct NativeGarageRenderer::State {
    const NativeFrontendBackground* background=nullptr;
    std::optional<NativePlayerCarRide> selectedRide;
    unsigned carLod=1;
    struct Mesh {
        graphics::Material* material=nullptr;
        graphics::Material* xboxMaterial=nullptr;
        graphics::Material* depthMaterial=nullptr;
        graphics::MaterialTechnique *ordinaryTechnique=nullptr,*shadowTechnique=nullptr;
        const render::SolidMesh* source=nullptr;
        const render::SolidModel* model=nullptr;
        GpuObject declaration;
        Format format{};
        bool fixedNoEnvironment=false;
        unsigned minimum=0,vertices=0;
        bool transparent=false;
        bool cullVehicleFaces=false;
        bool platform=false;
        unsigned platformOrder=0;
        bool ordinaryOnly=false;
        void BindSurface(const render::TextureAsset& surface) {
            // 6E0AB0 bypasses ChooseLevel for explicitly sorted textures.
            ordinaryOnly=surface.sortPriority!=0 || surface.sortMode==2;
            transparent=PublishNativeGaragePlatformSurface(material,surface);
            // AppendIndexedFromTextures (6E0AB0) queues signed, nonzero
            // TextureInfo priorities after ordinary geometry across all models.
            if(platform) {
                platformOrder=surface.sortPriority!=0 && surface.sortMode!=2
                    ? 0x80000000u | unsigned(static_cast<std::int8_t>(surface.sortPriority))
                    : unsigned(transparent);
            }
            if(xboxMaterial)PublishNativeGaragePlatformSurface(xboxMaterial,surface);
            // Publish_6C68B0 enables face culling for blended car materials
            // and for single-sided, non-cutout opaque ones.
            cullVehicleFaces=!platform && (transparent ||
                (surface.alphaTest!=1 && !(surface.surfaceFlags&2u)));
        }
        ~Mesh() {
            if(depthMaterial) graphics::ReleaseMaterial(depthMaterial);
            if(material) graphics::ReleaseMaterial(material);
            if(xboxMaterial) graphics::ReleaseMaterial(xboxMaterial);
        }
    };
    struct Model {
        const render::SolidModel* source=nullptr;
        std::vector<GpuObject> buffers;
        GpuObject indices;
        std::vector<std::unique_ptr<Mesh>> meshes;
        std::vector<Matrix> instances;
        bool reflect=true;
        bool castsShadow=true;
        bool visible=true;
    };
    std::vector<Model> models;
    std::vector<unsigned> platformOrder;
    bool vehicleOnly=false;
    bool vehicleFilteringReady=false;
    unsigned vehicleFilteringLevel=~0u;
    gpu::SamplerDesc vehicleFiltering{};
    unsigned vehicleTextureUnits=0;
    const render::NativeRaceEnvironment* raceEnvironment=nullptr;
    void* drivingShadowMap=nullptr;
    void* drivingShadowColourMap=nullptr;
    const Matrix* drivingShadowProjection=nullptr;
    const render::TextureArchive* sharedTextures=nullptr;
    bool xboxMaterialsReported=false;
    unsigned xboxMaterialCount=0;
    LightingMap materials;
    render::LightRig rig{};
    std::array<render::LightRig,2> profileRigs{};
    const float* sunDirection = nullptr;
    NativeGaragePlatformLighting platformLighting;
    void* environmentDevice=nullptr;
    std::filesystem::path environmentPath;
    std::filesystem::path profileEnvironmentPath;
    std::string profileEnvironmentPrefix;
    std::array<std::string,6> environmentFaces;
    std::unordered_map<unsigned,std::string> profileEnvironmentTags;
    std::unordered_map<std::string,std::unique_ptr<GpuObject>> profileEnvironments;
    unsigned garageType=0;
    MaterialAlphaMap materialAlpha;
    Matrix garageBody=identity;
    unsigned windowReflectionKey=0,windowReflectionFallbackKey=0;
    render::NativePcWorldEmitters worldEmitters;
    std::filesystem::path particlePlatformPath;
    struct ParticleGpu {
        graphics::Material* material=nullptr;
        GpuObject declaration,vertices,indices;
        ~ParticleGpu() { if(material) graphics::ReleaseMaterial(material); }
    } particleGpu;
    bool InitializeParticles(void* device,std::string& error) {
        if(worldEmitters.Groups().empty()) return true;
        if(graphics::CreateMaterial(device,"particles",nullptr,&particleGpu.material)<0)
            return Fail(error,"cannot create native PC particle material");
        particleGpu.declaration=Declaration(device,{"particles",24,false});
        if(!particleGpu.declaration.value || graphics::CreateBuffer(device,
           0x400*4*sizeof(render::NativePcWorldEmitters::Vertex),false,&particleGpu.vertices.value)<0)
            return Fail(error,"cannot create native PC particle vertices");
        std::array<std::uint16_t,0x400*6> indices;
        for(unsigned quad=0;quad<0x400;++quad) {
            const unsigned first=quad*4;
            const unsigned order[]{3,0,1,1,2,3}; // QuadBuffers::FillIndices.
            for(unsigned n=0;n<6;++n) indices[quad*6+n]=std::uint16_t(first+order[n]);
        }
        if(!Buffer(device,indices.data(),sizeof(indices),particleGpu.indices))
            return Fail(error,"cannot create native PC particle indices");
        for(const auto& group:worldEmitters.Groups()) for(const auto& emitter:group.emitters) {
            const unsigned key=Word(emitter.data.data()+0x98);
            if(!Texture(key) || !TextureImage(key))
                return Fail(error,"missing authored PC emitter texture "+std::to_string(key));
        }
        IntParameter(particleGpu.material,"ColorWriteMode",7);
        IntParameter(particleGpu.material,"Cull_Mode",unsigned(gpu::CullMode::None));
        IntParameter(particleGpu.material,"BaseMinTextureFilter",unsigned(vehicleFiltering.minFilter));
        IntParameter(particleGpu.material,"BaseMagTextureFilter",unsigned(vehicleFiltering.magFilter));
        IntParameter(particleGpu.material,"BaseMipTextureFilter",unsigned(vehicleFiltering.mipFilter));
        IntParameter(particleGpu.material,"BaseTextureFilterParam",vehicleFiltering.anisotropy);
        return true;
    }
    bool RenderParticles(void* device,const Matrix& view,const Matrix& viewProjection,std::string& error) {
        if(!particleGpu.material) return true;
        const auto saved=graphics::GetPipelineState(device);
        MatrixParameter(particleGpu.material,"WorldViewProj",viewProjection.data());
        bool okay=true;
        std::vector<render::NativePcWorldEmitters::Vertex> vertices;
        for(const auto& group:worldEmitters.Groups()) for(const auto& emitter:group.emitters) {
            if(emitter.particles.empty() || !okay) continue;
            render::NativePcWorldEmitters::BuildVertices(emitter,view.data(),vertices);
            void* destination=nullptr;
            const unsigned size=unsigned(vertices.size()*sizeof(vertices[0]));
            if(graphics::MapBuffer(particleGpu.vertices.value,0,size,&destination,graphics::MapAccess::Write)<0) {
                okay=false;break;
            }
            std::memcpy(destination,vertices.data(),size);
            if(graphics::UnlockBuffer(particleGpu.vertices.value)<0) {okay=false;break;}
            const unsigned key=Word(emitter.data.data()+0x98);
            TextureParameter(particleGpu.material,"diffusemap",TextureImage(key));
            PublishNativeGaragePlatformSurface(particleGpu.material,*Texture(key));
            unsigned passes=0;
            if(graphics::BeginMaterial(particleGpu.material,&passes,0)<0) {okay=false;break;}
            for(unsigned pass=0;pass<passes && okay;++pass) {
                if(graphics::BeginMaterialPass(particleGpu.material,pass)<0) {okay=false;break;}
                auto pipeline=graphics::GetPipelineState(device);
                pipeline.depth.test=true;pipeline.depth.write=false;
                pipeline.blend.colourMask=7;
                pipeline.raster.cull=gpu::CullMode::None;
                okay=graphics::SetPipelineState(device,pipeline)>=0 &&
                    graphics::SetVertexDeclaration(device,particleGpu.declaration.value)>=0 &&
                    graphics::SetStreamSource(device,0,particleGpu.vertices.value,0,24)>=0 &&
                    graphics::SetIndices(device,particleGpu.indices.value)>=0 &&
                    graphics::SubmitIndexed(device,gpu::Primitive::Triangles,0,0,
                        unsigned(emitter.particles.size()*6),0,unsigned(vertices.size()))>=0;
                okay=graphics::EndMaterialPass(particleGpu.material)>=0 && okay;
            }
            okay=graphics::EndMaterial(particleGpu.material)>=0 && okay;
        }
        okay=graphics::SetPipelineState(device,saved)>=0 && okay;
        return okay || Fail(error,"cannot submit native PC garage particles");
    }
    render::TextureArchive* textures=nullptr;
    render::TextureArchive selectedTextures;
    std::unordered_map<unsigned,unsigned> textureAliases;
    render::SolidArchive selectedGeometry;
    const render::TextureAsset* Texture(unsigned key) const {
        if(const auto alias=textureAliases.find(key);alias!=textureAliases.end())key=alias->second;
        if(const auto* texture=selectedTextures.Find(key))return texture;
        if(const auto* texture=textures->Find(key))return texture;
        return sharedTextures?sharedTextures->Find(key):nullptr;
    }
    void* TextureImage(unsigned key) const {
        if(const auto alias=textureAliases.find(key);alias!=textureAliases.end())key=alias->second;
        if(skin.value && key==skinKey)return skin.value;
        if(auto* image=selectedTextures.Image(key))return image;
        if(auto* image=textures->Image(key))return image;
        return sharedTextures?sharedTextures->Image(key):nullptr;
    }
    GpuObject skin;
    GpuObject environment;
    void* borrowedEnvironment=nullptr;
    unsigned skinKey=0;
    bool noVehicleEnvironment=false;
    camera::CameraFrame camera{};
    volatile unsigned gate=0,overrideEnabled=0,overrideSuppressed=0,overridePublished=0;
    volatile unsigned char limitsDisabled=0;
    camera::FramePublicationEnvironment publication{gate,overrideEnabled,overrideSuppressed,overridePublished,nullptr};
    camera::DampedPoseCameraMover mover{camera,publication,limitsDisabled};
    unsigned cameraKey=0,cameraActivation=0;
    float unit=1,spanScale=4;
    bool garageReflection=false,showVehicle=true;
    Matrix reflection=identity;
    GpuObject shadowColour,shadowDepth,shadowColourSurface,shadowDepthSurface;
    unsigned shadowWidth=0,shadowHeight=0;
    Matrix shadowTextureProjection=identity;

    bool CreateShadowTargets(platform::frontend::Window& window,std::string& error) {
        // ShadowTargets::Create (6C8770), with the same aspect-scaled extent.
        shadowHeight=::nfs::ShadowResolution();
        if(!shadowHeight)return true;
        shadowWidth=std::clamp(unsigned(float(shadowHeight)*float(window.Width())/float(window.Height())*0.75f),1u,16384u);
        void* device=window.Device();
        if(graphics::CreateImage(device,{{shadowWidth,shadowHeight},gpu::Format::BGRA8,1,1,1,true},&shadowColour.value)<0 ||
           graphics::CreateImage(device,{{shadowWidth,shadowHeight},gpu::Format::Depth24Stencil8,1,1,1,true},&shadowDepth.value)<0 ||
           graphics::GetTextureSurface(shadowColour.value,0,&shadowColourSurface.value)<0 ||
           graphics::GetTextureSurface(shadowDepth.value,0,&shadowDepthSurface.value)<0)
            return Fail(error,"cannot allocate native garage shadow targets");
        return true;
    }

    bool RefreshVehicleFiltering(void* device,std::string& error) {
        const unsigned level=platform::ReadNativeTextureFilteringLevel();
        if(vehicleFilteringReady&&vehicleFilteringLevel==level)return true;
        graphics::DeviceFeatures features;graphics::AdapterInfo adapter;
        if(graphics::DeviceCapabilities(device,&features)<0||graphics::QueryAdapter(nullptr,0,&adapter)<0)
            return Fail(error,"cannot query vehicle texture filtering capabilities");
        vehicleFiltering=platform::NativeTextureFiltering(level,features,adapter.vendorId);
        vehicleTextureUnits=std::min(features.textureUnits,16u);
        vehicleFilteringReady=true;vehicleFilteringLevel=level;
        for(auto& model:models)for(auto& mesh:model.meshes)for(auto* material:{mesh->material,mesh->xboxMaterial}) {
            if(!material)continue;
            if(material==mesh->xboxMaterial)FloatParameter(material,"MipMapBias",platform::NativeXboxMipMapBias(level));
            IntParameter(material,"BaseMinTextureFilter",unsigned(vehicleFiltering.minFilter));
            IntParameter(material,"BaseMagTextureFilter",unsigned(vehicleFiltering.magFilter));
            IntParameter(material,"BaseMipTextureFilter",unsigned(vehicleFiltering.mipFilter));
            IntParameter(material,"BaseTextureFilterParam",vehicleFiltering.anisotropy);
        }
        if(particleGpu.material) {
            // 6CFCE0's filtering publisher applies to the particles owner too.
            IntParameter(particleGpu.material,"BaseMinTextureFilter",unsigned(vehicleFiltering.minFilter));
            IntParameter(particleGpu.material,"BaseMagTextureFilter",unsigned(vehicleFiltering.magFilter));
            IntParameter(particleGpu.material,"BaseMipTextureFilter",unsigned(vehicleFiltering.mipFilter));
            IntParameter(particleGpu.material,"BaseTextureFilterParam",vehicleFiltering.anisotropy);
        }
        return true;
    }
    bool Add(void* device,const render::SolidModel& model,std::vector<Matrix> instances,std::string& error, bool platform=false, bool reflect=true,bool castsShadow=true,
            std::span<const std::pair<unsigned,unsigned>> localAliases={}) {
        const auto textureKey=[&](unsigned key) {
            for(const auto& [source,replacement]:localAliases)if(source==key)return replacement;
            return key;
        };
        // 6E44C0 gathers world/scenery and world vehicle listeners. The FE
        // backdrop belongs to 7A2200's later colour pass, not that caster
        // queue; its CAST_SHADOW_MAP name does not submit it to the depth map.
        const bool depthCaster=castsShadow&&!platform;
        Model owned; owned.source=&model; owned.instances=std::move(instances);owned.reflect=reflect;owned.castsShadow=depthCaster;
        if(!RefreshVehicleFiltering(device,error))return false;
        const auto& filtering=vehicleFiltering;
        owned.buffers.resize(model.vertexBuffers.size());
        for(unsigned i=0;i<model.vertexBuffers.size();++i)
            if(!Buffer(device,model.vertexBuffers[i].data(),model.vertexBuffers[i].size(),owned.buffers[i]))
                return Fail(error,"cannot upload garage vertices: "+model.name);
        if(!Buffer(device,model.indices.data(),model.indices.size()*2,owned.indices))
            return Fail(error,"cannot upload garage indices: "+model.name);
        for(const auto& source:model.meshes) {
            if(!source.indexCount) continue;
            // ModelRenderer rejects the clear replacement before
            // submitting a mesh. Keep the original holder's mesh and UVs.
            if(source.textureSlots[0]<model.textureKeys.size() &&
               textureKey(model.textureKeys[source.textureSlots[0]])==TextureKey("DEFAULTALPHA"))continue;
            auto mesh=std::make_unique<Mesh>(); mesh->source=&source; mesh->model=&model;
            mesh->platform=platform;
            mesh->format=MeshFormat(source.shaderIndex);
            if(!mesh->format.material) return Fail(error,"unsupported garage mesh format in "+model.name);
            const auto& bytes=model.vertexBuffers[source.vertexBuffer];
            if(bytes.size()%mesh->format.stride) return Fail(error,"unaligned garage vertex stream in "+model.name);
            const auto first=model.indices.begin()+source.indexOffset,last=first+source.indexCount;
            const auto range=std::minmax_element(first,last);
            mesh->minimum=*range.first; mesh->vertices=*range.second-*range.first+1;
            if(*range.second>=bytes.size()/mesh->format.stride) return Fail(error,"garage index exceeds vertices in "+model.name);
            mesh->declaration=Declaration(device,mesh->format);
            if(!mesh->declaration.value || graphics::CreateMaterial(device,mesh->format.material,nullptr,&mesh->material)<0)
                return Fail(error,"cannot create garage material in "+model.name);
            {
                // ShaderTechniques::Build/SelectAll chooses the best validated
                // depth-sampled shadow variant; reflected cars retain the
                // ordinary phase, as in FrontendSceneRenderer::RenderCars.
                int ordinaryQuality=-1,shadowQuality=-1;
                for(unsigned i=0;i<graphics::TechniqueCount(mesh->material);++i) {
                    auto* technique=graphics::TechniqueAt(mesh->material,i);
                    if(graphics::ValidateMaterialTechnique(mesh->material,technique)!=0)continue;
                    const int quality=graphics::TechniqueQuality(technique);
                    const int shadow=graphics::TechniqueShadowQuality(technique);
                    if(shadow==0&&quality>ordinaryQuality){ordinaryQuality=quality;mesh->ordinaryTechnique=technique;}
                    if(shadow==2&&quality>shadowQuality){shadowQuality=quality;mesh->shadowTechnique=technique;}
                }
                if((shadowDepth.value||drivingShadowMap) && depthCaster && graphics::CreateMaterial(device,"car_shadow_map",nullptr,&mesh->depthMaterial)<0)
                    return Fail(error,"cannot create native garage depth material");
                TextureParameter(mesh->material,"ShadowMap",vehicleOnly?drivingShadowMap:shadowDepth.value);
                // PublishSceneShadowTextures (6D7400) publishes both targets.
                // The colour target marks vehicle texels for car self-shadow rejection.
                TextureParameter(mesh->material,"ShadowColorMap",vehicleOnly?drivingShadowColourMap:shadowColour.value);
                FloatParameter(mesh->material,"ShadowMapScale",shadowWidth?1.0f/float(shadowWidth):0);
                FloatParameter(mesh->material,"InvShadowStrength",0.100000024f);
            }
            if(noVehicleEnvironment && source.shaderIndex==4) {
                for(unsigned i=0;i<graphics::TechniqueCount(mesh->material);++i) {
                    auto* technique=graphics::TechniqueAt(mesh->material,i);
                    if(std::string_view(graphics::TechniqueName(technique))=="car_no_env_fixed") {
                        if(graphics::SelectTechnique(mesh->material,technique)<0)
                            return Fail(error,"cannot select car without environment map");
                        mesh->fixedNoEnvironment=true;break;
                    }
                }
                if(!mesh->fixedNoEnvironment)return Fail(error,"missing car_no_env_fixed technique");
            }
            IntParameter(mesh->material,"ColorWriteMode",platform?7:15);
            IntParameter(mesh->material,"FEColorWriteFlag",15);
            IntParameter(mesh->material,"BaseMinTextureFilter",unsigned(filtering.minFilter));
            IntParameter(mesh->material,"BaseMagTextureFilter",unsigned(filtering.magFilter));
            IntParameter(mesh->material,"BaseMipTextureFilter",unsigned(filtering.mipFilter));
            IntParameter(mesh->material,"BaseTextureFilterParam",filtering.anisotropy);
            IntParameter(mesh->material,"Cull_Mode",unsigned(gpu::CullMode::None));
            const auto material=source.lightmapSlot<model.lightmapKeys.size()
                ?materials.find(model.lightmapKeys[source.lightmapSlot]):materials.end();
            mesh->transparent=source.shaderIndex==5 || (material!=materials.end() &&
                (Float(material->second.data()+0x50)<1 || Float(material->second.data()+0x54)<1));
            const unsigned blend[]{unsigned((source.flags&0x00200000u)!=0),128,
                unsigned(mesh->transparent),unsigned(gpu::BlendFactor::SourceAlpha),
                unsigned(gpu::BlendFactor::InverseSourceAlpha)};
            if(auto* p=graphics::FindMaterialParameter(mesh->material,"BlendState"))
                graphics::MaterialSetIntArray(mesh->material,p,blend,5);
            // Publish_6C68B0 uses the diffuse TextureInfo for frontend cars
            // too: it owns alpha testing, blending, depth writes and culling.
            if((platform || source.shaderIndex==2 || source.shaderIndex==4) && source.textureSlots[0]<model.textureKeys.size()) {
                if(const auto* diffuse=Texture(textureKey(model.textureKeys[source.textureSlots[0]])))mesh->BindSurface(*diffuse);
            }
            for(unsigned slot=0;slot<source.textureSlots.size();++slot) {
                const unsigned index=source.textureSlots[slot];
                void* image=index<model.textureKeys.size()?TextureImage(textureKey(model.textureKeys[index])):nullptr;
                static constexpr const char* parameters[]{"diffusemap","normalmap","heightmap","specularmap","opacitymap"};
                TextureParameter(mesh->material,parameters[slot],image);
            }
            TextureParameter(mesh->material,"EnvMapTex",environment.value?environment.value:borrowedEnvironment);
            MatrixParameter(mesh->material,"TextureOffsetMatrix",identity.data());
            const float offset[]{0,0,0,0}; VectorParameter(mesh->material,"TextureOffset",offset);
            // World/normal owners include the authored garage floor (3),
            // alongside car, reflection and glass owners.
            // prepared independently; no complete-profile commit is implied.
            if((!vehicleOnly||raceEnvironment)&&(source.shaderIndex==0||source.shaderIndex==1||source.shaderIndex==2||source.shaderIndex==3||source.shaderIndex==4||source.shaderIndex==5)) {
                if(graphics::CreateNativeXboxMaterial(device,mesh->format.material,&mesh->xboxMaterial)<0||
                   graphics::CopyCompatibleMaterialParameters(mesh->material,mesh->xboxMaterial)<0)
                    return Fail(error,"cannot prepare native garage Xbox material in "+model.name);
                FloatParameter(mesh->xboxMaterial,"MipMapBias",platform::NativeXboxMipMapBias(vehicleFilteringLevel));
                ++xboxMaterialCount;
            }
            owned.meshes.push_back(std::move(mesh));
        }
        models.push_back(std::move(owned)); return true;
    }
    bool RenderShadow(platform::frontend::Window& window,const Matrix& view,std::string& error) {
        if(!shadowDepth.value || !platform::ReadNativeVideoDetail(platform::NativeVideoDetail::ShadowDetail))return true;
        // 6E4652/6E49C9 gather the source frustum and submitted vehicle boxes.
        // Reuse the accepted 6E4A9E light-space fit rather than a separate fit.
        const float lightAspect=0.75f,lightAngle=1,worldAspect=1,worldAngle=0.5f;
        const float nearPlane=0.01f,farPlane=50;
        const float horizontal=(4.0f/3.0f*float(window.Height())/float(window.Width()))/1.047485948f;
        const render::ShadowFrustumSettings frustumSettings{lightAspect,lightAngle,worldAspect,worldAngle,nearPlane,farPlane,horizontal};
        render::Frustum frustum;Matrix cameraProjection;
        render::BuildShadowFrustum(frustumSettings,camera,lightAspect,lightAngle,cameraProjection.data(),frustum);
        std::vector<float> points;
        points.reserve(24+models.size()*24);
        for(const auto& corner:frustum.corners)points.insert(points.end(),corner,corner+3);
        for(const auto& model:models) {
            if(!model.visible||model.meshes.empty()||model.meshes.front()->platform)continue;
            for(const auto& world:model.instances) {
                const auto worldView=Product(world,view);
                float corners[24];render::AppendShadowBoundsCorners(corners,model.source->minimum.data(),model.source->maximum.data());
                for(unsigned i=0;i<8;++i) {
                    float transformed[3];graphics::Vec3TransformCoordArray(transformed,12,corners+i*3,12,worldView.data(),1);
                    points.insert(points.end(),transformed,transformed+3);
                }
            }
        }
        // Original controls 901A84..901AA0 and cleared 9885BC/C0 offsets.
        const float fitNear=20,offset=0,farScale=10,heightScale=10,widthScale=1.5f;
        const unsigned orthoWidth=0x40000000u,orthoHeight=0x3f800000u,orthoNear=0x3f000000u,orthoFar=0x40200000u;
        const render::ShadowProjectionSettings fit{fitNear,offset,offset,farScale,heightScale,widthScale,orthoWidth,orthoHeight,orthoNear,orthoFar};
        render::ShadowProjectionResult projection;
        render::FitShadowProjection(fit,view.data(),platformLighting.direction.data(),points.data(),points.data()+points.size(),projection);
        Matrix bias{0.5f,0,0,0,0,-0.5f,0,0,0,0,1,0,0.5f+0.5f/float(shadowWidth),0.5f+0.5f/float(shadowHeight),0,1};
        Matrix lightProjection;std::copy_n(projection.viewProjection,16,lightProjection.begin());
        shadowTextureProjection=Product(lightProjection,bias);
        void* device=window.Device();GpuObject back,depth;
        if(graphics::GetBackBuffer(device,&back.value)<0||graphics::GetDepthSurface(device,&depth.value)<0)
            return Fail(error,"cannot retain native garage frame targets");
        const auto saved=graphics::GetPipelineState(device);
        const auto restore=[&] {
            bool restored=graphics::SetRenderTarget(device,0,back.value)>=0;
            restored=(graphics::SetDepthSurface(device,depth.value)>=0)&&restored;
            restored=(graphics::SetViewport(device,{0,0,window.Width(),window.Height(),0,1})>=0)&&restored;
            restored=(graphics::SetPipelineState(device,saved)>=0)&&restored;
            return restored;
        };
        bool okay=graphics::SetRenderTarget(device,0,shadowColourSurface.value)>=0 &&
            graphics::SetDepthSurface(device,shadowDepthSurface.value)>=0 &&
            graphics::SetViewport(device,{0,0,shadowWidth,shadowHeight,0,1})>=0 &&
            graphics::Clear(device,0,nullptr,7,0xff000000u,1,0)>=0;
        if(okay)okay=DrawShadowCasters(device,lightProjection);
        const bool restored=restore();
        return (okay&&restored)||Fail(error,"cannot render native garage shadow pass");
    }
    bool DrawShadowCasters(void* device,const Matrix& lightProjection){
        bool okay=true;
        for(auto& model:models) {
            if(!okay||!model.visible||!model.castsShadow||!showVehicle)continue;
            for(const auto& world:model.instances)for(auto& owned:model.meshes) {
                auto& mesh=*owned;if(!okay||mesh.transparent||!mesh.depthMaterial)continue;
                const auto wvp=Product(world,lightProjection);
                MatrixParameter(mesh.depthMaterial,"WorldViewProj",wvp.data());
                IntParameter(mesh.depthMaterial,"ColorWriteMode",15);
                unsigned passes=0;
                if(graphics::BeginMaterial(mesh.depthMaterial,&passes,0)<0){okay=false;break;}
                for(unsigned pass=0;pass<passes&&okay;++pass) {
                    if(graphics::BeginMaterialPass(mesh.depthMaterial,pass)<0){okay=false;break;}
                    auto pipeline=graphics::GetPipelineState(device);
                    pipeline.depth.test=pipeline.depth.write=true;
                    pipeline.depth.compare=gpu::Compare::LessEqual;
                    pipeline.blend.enabled=pipeline.fragment.alphaTest=false;
                    pipeline.blend.colourMask=15;pipeline.raster.cull=gpu::CullMode::None;
                    // ShadowPassRenderer::ApplyBias (6E54E0), 24-bit depth unit.
                    const float scale=std::max(1.0f,float(std::max(shadowWidth,shadowHeight))/3072.0f);
                    pipeline.raster.depthBias=4*scale*5.960465e-8f;pipeline.raster.slopeBias=4*scale;
                    const auto& source=*mesh.source;
                    okay=graphics::SetPipelineState(device,pipeline)>=0 &&
                        graphics::SetVertexDeclaration(device,mesh.declaration.value)>=0 &&
                        graphics::SetStreamSource(device,0,model.buffers[source.vertexBuffer].value,0,mesh.format.stride)>=0 &&
                        graphics::SetIndices(device,model.indices.value)>=0 &&
                        graphics::SubmitIndexed(device,gpu::Primitive::Triangles,0,source.indexOffset,source.indexCount,mesh.minimum,mesh.vertices)>=0;
                    okay=graphics::EndMaterialPass(mesh.depthMaterial)>=0&&okay;
                }
                okay=graphics::EndMaterial(mesh.depthMaterial)>=0&&okay;
            }
        }
        return okay;
    }
    bool ApplyLighting(Mesh& mesh,const Matrix& world,const Matrix& view,void* device,
                       std::array<render::NativeVehicleInstanceLights,2>& instanceLights) {
        const bool xbox=mesh.xboxMaterial&&mesh.material==mesh.xboxMaterial;
        float skyScale=1,shadowColour[4]{1,1,1,1};
        if(mesh.source->shaderIndex==4) {
            if(!xbox) {
                // MaterialConstants (6C7758) scales PC car specular RGB by
                // sky+60, including the car-shader windows and wheel rims.
                skyScale=raceEnvironment?raceEnvironment->CarSpecularScale():platformLighting.CarSpecularScale();
            } else if(vehicleOnly) {
                if(!raceEnvironment||!render::ReadNativeXboxCarShadow(device,shadowColour))return false;
                skyScale=raceEnvironment->CarSpecularScale();
            } else if(!render::ReadNativeXboxCarLighting(device,platformLighting.collectionKey,skyScale,shadowColour))return false;
        }
        render::DirectionalLightRuntime runtime{nullptr,nullptr,nullptr,unit,unit,unit,nullptr,nullptr,nullptr};
        // CarViewRenderer 74E3xx selects the garage rig before light-space
        // publication. SetupShaperLights replaces that rig for console draws.
        auto& activeRig=xbox&&!vehicleOnly?profileRigs[garageType==5]:rig;
        // 74E437 builds spherical shaper lights in the scenery's Z-up
        // coordinates. The driving renderer supplies Y-up world and view.
        const auto lightWorld=raceEnvironment?Product(world,drivingToScenery):world;
        const auto lightView=raceEnvironment?Product(sceneryToDriving,view):view;
        float scenerySun[4]{};
        if(raceEnvironment)graphics::Vec4Transform(scenerySun,sunDirection,drivingToScenery.data());
        const auto* lightSun=raceEnvironment?scenerySun:sunDirection;
        auto& cache=instanceLights[xbox&&!vehicleOnly];
        const auto& lights=cache.Get(false,activeRig,lightWorld.data()+12,lightWorld.data(),lightView.data(),runtime,lightSun);
        MatrixParameter(mesh.material,"LocalColourMatrix",const_cast<const unsigned*>(lights.colourWords[0]));
        MatrixParameter(mesh.material,"LocalDirectionMatrix",const_cast<const unsigned*>(lights.directionWords[0]));
        const auto& keys=mesh.model->lightmapKeys;
        const unsigned slot=mesh.source->lightmapSlot;
        auto found=slot<keys.size()?materials.find(keys[slot]):materials.end();
        // Find_502820 returns the streamed DEFAULT owner for an unresolved
        // key. Preserve that path until a ride supplies its paint override.
        if(found==materials.end()) found=materials.find(0x2c420d64u);
        if(found!=materials.end()) {
            render::MaterialLightingParameters parameters;
            std::memcpy(&parameters,found->second.data(),sizeof parameters);
            MaterialPublication context{mesh.material,int(mesh.source->shaderIndex),static_cast<unsigned char>(!mesh.fixedNoEnvironment),device};
            context.xbox=xbox;context.specularScale=skyScale;
            render::xbox360::LightMaterialCopy copy{};
            const auto& selected=xbox?render::xbox360::ResolveLightMaterial(parameters,copy):parameters;
            render::MaterialLightingRuntime materialRuntime{&context,
                [](void* p) { auto& c=*static_cast<MaterialPublication*>(p); return render::MaterialLightingShader{c.format,c.program}; },
                [](void* p) {return static_cast<MaterialPublication*>(p)->xbox;},
                [](void* p)->const volatile float* {return &static_cast<MaterialPublication*>(p)->specularScale;},
                [](void*) {return false;},spanScale,unit,unit,MaterialVector,MaterialScalar,
                [](void* p,const graphics::SurfaceLighting& value) {graphics::SetSurfaceLighting(static_cast<MaterialPublication*>(p)->device,value);},
                [](void* p,unsigned value) {graphics::SetSurfaceTint(static_cast<MaterialPublication*>(p)->device,value);}};
            render::MaterialConstants::Apply(selected,mesh.source->flags,materialRuntime);
            if(xbox&&mesh.source->shaderIndex==4) {
                const bool mapped=&selected!=&parameters;
                if(!mapped&&found->second.validBytes<0xa8)return false;
                const float metallic=mapped?copy.metallicScale:Float(found->second.data()+0xa0);
                const float hotspot=mapped?copy.specularHotSpot:Float(found->second.data()+0xa4);
                FloatParameter(mesh.material,"MetallicScale",metallic);
                volatile float scaled=skyScale*hotspot;
                FloatParameter(mesh.material,"SpecularHotSpot",scaled);
            }
        }
        if(mesh.fixedNoEnvironment) {
            // The fixed car branch (ShaderTechniques/730..) consumes the
            // same native light context through scene lights, without a cube.
            const auto& worldLights=cache.Get(true,activeRig,lightWorld.data()+12,lightWorld.data(),lightView.data(),runtime,lightSun);
            for(unsigned i=0;i<8;++i) {
                if(i<2) {
                    graphics::SceneLight light;light.kind=graphics::LightKind::Directional;
                    for(unsigned n=0;n<3;++n) {
                        light.diffuse[n]=light.specular[n]=std::bit_cast<float>(unsigned(worldLights.colourWords[i][n]));
                        light.direction[n]=-std::bit_cast<float>(unsigned(worldLights.directionWords[n][i]));
                    }
                    if(raceEnvironment){
                        const auto direction=light.direction;
                        light.direction[0]=-direction[1];
                        light.direction[1]=direction[2];
                        light.direction[2]=direction[0];
                    }
                    graphics::SetSceneLight(device,i,light);
                }
                graphics::EnableSceneLight(device,i,i<2);
            }
        }
        // World geometry carries the baked garage lighting in vertex colours.
        const float white[]{1,1,1,1},black[]{0,0,0,0};
        VectorParameter(mesh.material,"AmbientColour",white);
        VectorParameter(mesh.material,"DiffuseColour",black);
        // 006D7400 runs the shared sky/light publication for glass as well.
        // Its LocalLightVec must not remain the zero-initialized parameter.
        const bool environmentLighting=mesh.platform||(!vehicleOnly&&mesh.source->shaderIndex==5);
        if(environmentLighting) platformLighting.Publish(mesh.material,world.data());
        VectorParameter(mesh.material,"ShadowColour",xbox&&mesh.source->shaderIndex==4?shadowColour:white);
        if(!environmentLighting&&!(xbox&&raceEnvironment)) {
            // Vehicle preview materials retain their neutral no-fog state.
            // Platform lighting publishes the authored sky fog above.
            const float noFog[]{0,1,0,0};
            VectorParameter(mesh.material,"Fog_Const_3",noFog);
            IntParameter(mesh.material,"DoFog",0);
        }
        FloatParameter(mesh.material,"Brightness",1);
        if(xbox&&environmentLighting&&!render::PublishNativeXboxGarageEnvironment(device,mesh.material,platformLighting.collectionKey))return false;
        // The car owner's exponent belongs to its authored light material;
        // the shared world/glass publication's 11 is not a car override.
        if(xbox&&raceEnvironment&&mesh.source->shaderIndex!=4)raceEnvironment->PublishVehicle(mesh.material,world.data());
        if(xbox&&mesh.source->shaderIndex==4&&!render::PublishNativeXboxCarTreatment(device,mesh.material,!vehicleOnly))return false;
        return true;
    }
};

NativeGarageRenderer::NativeGarageRenderer():state_(std::make_unique<State>()) {}
NativeGarageRenderer::~NativeGarageRenderer()=default;
void NativeGarageRenderer::Release(){skyPhase_=SkyPhase();state_.reset();}
render::NativeSkyPhase NativeGarageRenderer::SkyPhase() const {
    return state_&&!state_->models.empty()&&!state_->vehicleOnly?state_->platformLighting.SkyPhase():skyPhase_;
}
void NativeGarageRenderer::SetSkyPhase(render::NativeSkyPhase value) {
    skyPhase_=value;
    if(state_&&!state_->models.empty()&&!state_->vehicleOnly)state_->platformLighting.SetSkyPhase(value);
}
bool NativeGarageRenderer::PrepareProfileResources(platform::frontend::Window& window,std::string& error) {
    if(state_ && state_->background && state_->carLod!=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::CarLod)) {
        const auto* background=state_->background;
        auto* textures=state_->textures;
        const auto ride=state_->selectedRide;
        if(!Initialize(window,*background,*textures,error,ride?&*ride:nullptr))return false;
    }
    if(ConfiguredGraphicsProfile()!=GraphicsProfile::Xbox360)return true;
    auto& state=*state_;
    if(state.vehicleOnly||!state.profileEnvironments.empty())return true;
    if(state.profileEnvironmentPath.empty())return Fail(error,"missing console garage environment manifest");
    render::TextureArchive archive;
    if(!archive.Load(platform::BundledAssetPath(state.profileEnvironmentPath),error))return false;
    std::unordered_map<std::string,std::unique_ptr<GpuObject>> candidates;
    for(const auto& [type,tag]:state.profileEnvironmentTags) {
        if(candidates.contains(tag))continue;
        auto cube=std::make_unique<GpuObject>();
        for(unsigned face=0;face<state.environmentFaces.size();++face) {
            const auto separator=state.environmentFaces[face].rfind('_');
            if(separator==std::string::npos)return Fail(error,"invalid garage environment face suffix");
            const auto name=state.profileEnvironmentPrefix+tag+state.environmentFaces[face].substr(separator);
            const auto* image=archive.Find(TextureKey(name));
            // Exact supplied console-face contract from PrepareProfileCubes.
            if(!image||image->width!=256||image->height!=256||image->levels!=1||
               image->format!=gpu::Format::BGRA8||image->pixels.size()!=256*256*4)
                return Fail(error,"missing authored console garage environment face: "+name);
            if(face==0&&graphics::native::CreateImage(window.Device(),{{256,256},gpu::Format::BGRA8,1,6},&cube->value)<0)
                return Fail(error,"cannot create console garage environment cube");
            graphics::ImageMapping destination{};
            if(graphics::native::MapCubeTexture(cube->value,face,0,&destination,graphics::MapAccess::Write)<0)
                return Fail(error,"cannot map console garage environment face");
            const bool valid=destination.bits&&destination.pitch>=256*4;
            if(valid)for(unsigned row=0;row<256;++row)
                std::memcpy(static_cast<unsigned char*>(destination.bits)+row*destination.pitch,
                    image->pixels.data()+row*256*4,256*4);
            const bool uploaded=graphics::native::UnlockCubeTexture(cube->value,face,0)>=0;
            if(!valid||!uploaded)return Fail(error,"cannot upload console garage environment face");
        }
        candidates.emplace(tag,std::move(cube));
    }
    if(candidates.empty())return Fail(error,"missing console garage environment variants");
    state.profileEnvironments=std::move(candidates);
    LogInfo("Native console garage environment cubes prepared: %u authored variants",unsigned(state.profileEnvironments.size()));
    return true;
}

bool NativeGarageRenderer::InitializeVehicle(platform::frontend::Window& window,
        render::TextureArchive& textures,std::span<const car::NativeVehicleDraw> draws,
        std::span<const std::filesystem::path> materialPaths,
        const car::NativeVehicleLighting& lighting,unsigned paintKey,std::string& error,
        const car::NativeVehicleSkin* skin,unsigned windowTintKey,
        std::span<const std::pair<unsigned,unsigned>> textureAliases,unsigned rimPaintKey) {
    if(draws.empty()) return Fail(error,"no native vehicle solids selected");
    auto next=std::make_unique<State>(); next->textures=&textures;
    next->vehicleOnly=true;
    next->noVehicleEnvironment=lighting.environment==nullptr;
    std::memcpy(&next->rig,&lighting.rig,sizeof next->rig);
    next->sunDirection=lighting.sunDirection;
    next->borrowedEnvironment=lighting.environment;
    next->raceEnvironment=lighting.sky;
    next->drivingShadowMap=lighting.shadowMap;
    next->drivingShadowColourMap=lighting.shadowColourMap;
    next->drivingShadowProjection=lighting.shadowProjection;
    next->shadowWidth=lighting.shadowWidth;
    next->shadowHeight=lighting.shadowHeight;
    next->sharedTextures=lighting.sharedTextures;
    for(const auto& [source,replacement]:textureAliases)next->textureAliases[source]=replacement;
    if(next->raceEnvironment) {
        // Shared shader lookup 006D7400 uses the same named texture and
        // GetTextureInfo warning fallback in frontend and world views.
        std::ifstream manifest(::nfs::platform::BundledAssetPath("manifests/garage-scene.txt"));
        if(!manifest)return Fail(error,"cannot open shared vehicle material bindings");
        std::string line;
        while(std::getline(manifest,line)) {
            std::istringstream row(line);std::string kind,name;row>>kind;
            if(kind=="material-alpha") {
                unsigned key;float minimum,end;
                if(!(row>>std::hex>>key>>std::dec>>minimum>>end)||!std::isfinite(minimum)||!std::isfinite(end))
                    return Fail(error,"invalid shared vehicle material alpha policy");
                next->materialAlpha[key]={std::bit_cast<unsigned>(minimum),std::bit_cast<unsigned>(end)};
                continue;
            }
            if(kind!="window-reflection"&&kind!="window-reflection-fallback")continue;
            if(!(row>>name))return Fail(error,"invalid shared vehicle reflection binding");
            (kind=="window-reflection"?next->windowReflectionKey:next->windowReflectionFallbackKey)=TextureKey(name);
        }
        if(!next->windowReflectionKey||!next->windowReflectionFallbackKey||!next->sharedTextures)
            return Fail(error,"incomplete shared vehicle reflection producer");
    }
    if(skin && skin->key) {
        const auto count=std::size_t(skin->width)*skin->height;
        if(!count || count!=skin->pixels.size() || count>std::numeric_limits<unsigned>::max()/4 ||
           graphics::native::CreateImage(window.Device(),{{skin->width,skin->height},gpu::Format::BGRA8,1},&next->skin.value)<0 ||
           graphics::native::UploadImage(next->skin.value,0,skin->pixels.data(),skin->width*4,unsigned(count*4))<0)
            return Fail(error,"cannot upload native vehicle skin");
        next->skinKey=skin->key;
        if(!BindSkinAliases(next->skinKey,next->textureAliases,error))return false;
    }
    for(const auto& path:materialPaths) if(!LoadMaterials(path,next->materials,error,&next->materialAlpha)) return false;
    if(paintKey) {
        const auto found=next->materials.find(paintKey);
        if(found==next->materials.end()) return Fail(error,"missing selected vehicle paint material");
        next->materials[0xd6d6080au]=found->second;
    }
    if(windowTintKey) {
        const auto found=next->materials.find(windowTintKey);
        if(found!=next->materials.end())next->materials[0x471a1dcau]=found->second;
    }
    if(rimPaintKey) {
        const auto found=next->materials.find(rimPaintKey);
        if(found!=next->materials.end())for(unsigned key:{0x22719fa9u,0xfd102a92u,0x12049251u})next->materials[key]=found->second;
    }
    // Resolve the same selected geometry, holder/ride aliases and composite
    // owner used below. Reflected/depth/additional materials reuse these
    // images; environment/shadow targets remain borrowed GPU owners.
    const std::vector<std::pair<unsigned,unsigned>> resolvedAliases(
        next->textureAliases.begin(),next->textureAliases.end());
    const unsigned reflectionKeys[]{next->windowReflectionKey,next->windowReflectionFallbackKey};
    for(unsigned key:car::NativeVehicleTextureKeys(draws,resolvedAliases,next->skinKey,reflectionKeys))
        if(textures.Find(key) && !textures.EnsureImage(window.Device(),key,error))return false;
    for(const auto& draw:draws) {
        if(!draw.model) return Fail(error,"missing selected native vehicle solid");
        if(!next->Add(window.Device(),*draw.model,{draw.world},error,false,true,draw.castsShadow,draw.textureAliases)) return false;
    }
    state_=std::move(next); return true;
}

bool NativeGarageRenderer::Initialize(platform::frontend::Window& window,
        const NativeFrontendBackground& background,render::TextureArchive& textures,std::string& error,
        const NativePlayerCarRide* selectedRide) {
    auto next=std::make_unique<State>(); next->textures=&textures;
    next->background=&background;
    if(selectedRide)next->selectedRide=*selectedRide;
    next->carLod=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::CarLod);
    const auto preparing=std::chrono::steady_clock::now();
    std::ifstream manifest(::nfs::platform::BundledAssetPath("manifests/garage-scene.txt"));
    if(!manifest) return Fail(error,"cannot open garage-scene.txt");
    std::vector<std::string> platformNames,platformPrefixes,platformExclusions;
    std::filesystem::path environmentPath;
    std::array<std::string,6> environmentFaces;
    std::string line; unsigned lightCount=0,skyOwner=0,skyKey=0;
    std::array<unsigned,2> profileLightCounts{};
    while(std::getline(manifest,line)) {
        std::istringstream row(line); std::string kind; row>>kind;
        if(kind.empty() || kind[0]=='#') continue;
        if(kind=="platform") {
            std::string name,legacyRole;
            if(!(row>>name))return Fail(error,"invalid garage platform name");
            // Accept the former caster hint in existing external manifests.
            row>>legacyRole;
            if(!legacyRole.empty()&&legacyRole!="shadow")return Fail(error,"invalid garage platform role");
            platformNames.push_back(std::move(name));
        }
        else if(kind=="platform-prefix" || kind=="platform-exclude") {
            std::string pattern;
            if(!(row>>pattern))return Fail(error,"invalid garage platform selector");
            (kind=="platform-prefix"?platformPrefixes:platformExclusions).push_back(std::move(pattern));
        }
        else if(kind=="environment") {std::string path;row>>path;environmentPath=path;}
        else if(kind=="profile-environment") {
            std::string path;if(!(row>>path))return Fail(error,"invalid console garage environment path");
            next->profileEnvironmentPath=path;
        }
        else if(kind=="profile-environment-prefix") {
            if(!(row>>next->profileEnvironmentPrefix))return Fail(error,"invalid console garage environment prefix");
        }
        else if(kind=="window-reflection") {
            std::string name;if(!(row>>name))return Fail(error,"invalid garage window-reflection binding");
            next->windowReflectionKey=TextureKey(name);
        }
        else if(kind=="window-reflection-fallback") {
            std::string name;if(!(row>>name))return Fail(error,"invalid garage window-reflection fallback");
            next->windowReflectionFallbackKey=TextureKey(name);
        }
        else if(kind=="garage-texture-alias"||kind=="vehicle-window-alias") {
            std::string source,replacement;
            if(!(row>>source>>replacement))return Fail(error,"invalid garage texture alias");
            next->textureAliases[TextureKey(source)]=TextureKey(replacement);
        }
        else if(kind=="material-alpha") {
            unsigned key;float minimum,end;
            if(!(row>>std::hex>>key>>std::dec>>minimum>>end)||!std::isfinite(minimum)||!std::isfinite(end))
                return Fail(error,"invalid garage material alpha policy");
            next->materialAlpha[key]={std::bit_cast<unsigned>(minimum),std::bit_cast<unsigned>(end)};
        }
        else if(kind=="vehicle-light-alias"||kind=="vehicle-brake-alias"||kind=="vehicle-skin-template"||kind=="vehicle-skin-alias")continue; // Parsed with the selected ride below.
        else if(kind=="profile-environment-tag") {
            unsigned type;std::string tag;
            if(!(row>>type>>tag)||type<1||type>5||!next->profileEnvironmentTags.emplace(type,tag).second)
                return Fail(error,"invalid console garage environment variant");
        }
        else if(kind=="environment-face") {
            unsigned face;std::string name;
            if(!(row>>face>>name) || face>=environmentFaces.size() || !environmentFaces[face].empty())
                return Fail(error,"invalid garage environment face record");
            environmentFaces[face]=std::move(name);
        }
        else if(kind=="sky") {
            if(!(row>>std::hex>>skyOwner>>skyKey)) return Fail(error,"invalid garage sky record");
        }
        else if(kind=="light" && lightCount<3) {
            auto& light=next->rig.lights[lightCount++];
            unsigned type;float heading,pitch,r,g,b,intensity;
            if(!(row>>type>>heading>>pitch>>r>>g>>b>>intensity) || type>1)
                return Fail(error,"invalid garage directional light record");
            light.kind=type;light.heading=heading;light.pitch=pitch;
            light.colour[0]=r;light.colour[1]=g;light.colour[2]=b;light.intensity=intensity;
        } else if(kind=="profile-light") {
            unsigned variant,type;float heading,pitch,r,g,b,intensity;
            if(!(row>>variant>>type>>heading>>pitch>>r>>g>>b>>intensity)||
               (variant!=0&&variant!=5)||type>1||profileLightCounts[variant==5]>=3)
                return Fail(error,"invalid console garage directional light record");
            auto& light=next->profileRigs[variant==5].lights[profileLightCounts[variant==5]++];
            light.kind=type;light.heading=heading;light.pitch=pitch;
            light.colour[0]=r;light.colour[1]=g;light.colour[2]=b;light.intensity=intensity;
        } else return Fail(error,"unknown garage-scene.txt record: "+kind);
    }
    if((platformNames.empty()&&platformPrefixes.empty()) || lightCount!=3||!next->windowReflectionKey||!next->windowReflectionFallbackKey) return Fail(error,"incomplete garage scene manifest");
    if(profileLightCounts[0]!=3||profileLightCounts[1]!=3)return Fail(error,"incomplete console garage light rigs");
    for(unsigned type=1;type<=5;++type)
        if(!next->profileEnvironmentTags.contains(type))return Fail(error,"incomplete console garage environment variants");
    // FrontendTextures::QueueCubeMap6BF690 / CopyCubeFace6BF5A0 use
    // FEManager::PlatformTag516E90 for the current garage in PC too.
    // The external tags are shared with the console replacement faces.
    const auto environmentTag=next->profileEnvironmentTags.find(background.GarageType());
    if(environmentTag==next->profileEnvironmentTags.end())return Fail(error,"missing current garage environment tag");
    for(auto& face:environmentFaces) {
        const auto separator=face.rfind('_');
        if(separator==std::string::npos)return Fail(error,"invalid garage environment face name");
        face=environmentTag->second+face.substr(separator);
    }
    next->environmentFaces=environmentFaces;
    // FrontendTextures 6BF690/6BF5A0 copies the six authored garage faces
    // into the managed cube. FE shaders sample this owner instead of the
    // game's dynamic environment target (PublishShadowTextures 6C5B80).
    next->environmentDevice=window.Device();
    next->environmentPath=environmentPath;
    const bool reuseEnvironment=state_ && state_->environment.value &&
        state_->environmentDevice==window.Device() && state_->environmentPath==environmentPath &&
        state_->environmentFaces==environmentFaces;
    if(reuseEnvironment) {
        // The old state owns the cube until the replacement scene is complete.
        next->borrowedEnvironment=state_->environment.value;
    } else {
        render::TextureArchive environmentTextures;
        if(environmentPath.empty() || !environmentTextures.Load(environmentPath,error))
            return Fail(error,"cannot load garage environment: "+error);
        for(unsigned face=0;face<environmentFaces.size();++face) {
            const auto* image=environmentTextures.Find(TextureKey(environmentFaces[face]));
            if(environmentFaces[face].empty() || !image || image->width!=image->height ||
               image->format!=gpu::Format::BGRA8 || image->pixels.size()<std::size_t(image->width)*image->height*4)
                return Fail(error,"unsupported garage environment face: "+environmentFaces[face]);
            if(face==0) {
                if(graphics::native::CreateImage(window.Device(),{{image->width,image->height},
                    gpu::Format::BGRA8,1,6},&next->environment.value)<0)
                    return Fail(error,"cannot create garage environment cube");
            } else {
                gpu::ImageDesc description{};
                if(graphics::native::GetImageDescription(next->environment.value,&description)<0 ||
                   description.size.width!=image->width)
                    return Fail(error,"inconsistent garage environment dimensions");
            }
            graphics::ImageMapping destination{};
            if(graphics::native::MapCubeTexture(next->environment.value,face,0,&destination,graphics::MapAccess::Write)<0)
                return Fail(error,"cannot map garage environment face");
            const unsigned pitch=image->width*4;
            const bool valid=destination.bits && destination.pitch>=pitch;
            if(valid) for(unsigned row=0;row<image->height;++row)
                std::memcpy(static_cast<unsigned char*>(destination.bits)+row*destination.pitch,
                    image->pixels.data()+row*pitch,pitch);
            const bool uploaded=graphics::native::UnlockCubeTexture(next->environment.value,face,0)>=0;
            if(!valid || !uploaded) return Fail(error,"cannot upload garage environment face");
        }
    }
    const auto environmentReady=std::chrono::steady_clock::now();
    for(const auto& file:{std::filesystem::path("GLOBAL/GlobalB.lzc"),background.PlatformPath(),background.CarGeometryPath()})
        if(!LoadMaterials(file,next->materials,error,&next->materialAlpha)) return false;
    if(!next->CreateShadowTargets(window,error))return false;
    for(const auto& name:platformNames)
        if(!background.Platform().Find(name))return Fail(error,"missing authored garage model: "+name);
    const auto uppercase=[](std::string text) {
        for(char& c:text)if(c>='a'&&c<='z')c-=32;
        return text;
    };
    for(auto& prefix:platformPrefixes)prefix=uppercase(std::move(prefix));
    for(auto& exclude:platformExclusions)exclude=uppercase(std::move(exclude));
    unsigned platformCount=0;
    // GatherPassFlags_7A9090 walks the retained package ring in load order;
    // ObjectPackage::Load_5070E0 appends to that ring. Emit_7A1EF0 with
    // select=1 vetoes NEXTGEN only, including numbered shadow/reflection
    // backdrop models in the colour pass. Preserve that order here too.
    for(const auto& model:background.Platform().Models()) {
        const auto name=uppercase(model.name);
        const bool selected=std::find(platformNames.begin(),platformNames.end(),model.name)!=platformNames.end() ||
            std::any_of(platformPrefixes.begin(),platformPrefixes.end(),[&](const auto& prefix){return name.starts_with(prefix);});
        const bool excluded=std::any_of(platformExclusions.begin(),platformExclusions.end(),
            [&](const auto& exclude){return name.find(exclude)!=std::string::npos;});
        if(!selected||excluded)continue;
        if(!next->Add(window.Device(),model,{NativeGaragePlatformTransform(background.GarageType())},error,true))return false;
        ++platformCount;
    }
    for(const auto& model:next->models)
        for(const auto& mesh:model.meshes)next->platformOrder.push_back(mesh->platformOrder);
    std::sort(next->platformOrder.begin(),next->platformOrder.end());
    next->platformOrder.erase(std::unique(next->platformOrder.begin(),next->platformOrder.end()),next->platformOrder.end());
    if(!platformCount)return Fail(error,"missing authored garage platform models");
    attrib::NativeAttributeImage attributes;
    if(!attributes.Load("GLOBAL/attributes.bin","db",error)) return false;
    next->particlePlatformPath=background.PlatformPath();
    if(!next->worldEmitters.Load(next->particlePlatformPath,attributes,error)) return false;
    if(!next->InitializeParticles(window.Device(),error)) return false;
    if(!next->platformLighting.Load(attributes,skyOwner,skyKey,error)) return false;
    const auto platformReady=std::chrono::steady_clock::now();
    std::string carName(background.CarResourceName());
    for(char& c:carName) if(c>='A'&&c<='Z') c+='a'-'A';
    const auto* ecar=attributes.Find(0xa5b543b7u,::nfs::HashString(carName.c_str()));
    if(!ecar || !attributes.Range(ecar->base+0x10,64)) return Fail(error,"missing garage vehicle wheel layout");
    NativeCarPartResolver parts;
    if(!parts.Load(".",error)) return false;
    InitialRide ride;
    if(selectedRide) ride.model=selectedRide->modelName;
    else if(!ReadInitialRide(ride,error)) return false;
    if(ride.model!=background.CarResourceName()) return Fail(error,"garage preview model differs from initial ride");
    const auto partIndex=[&](unsigned slot) {
        if(selectedRide)return int(selectedRide->parts[slot]);
        // CreatePresetCar 590A20 leaves absent preset entries uninstalled.
        const unsigned key=ride.parts[slot];
        return key<=1 ? -1 : parts.Resolve(ride.model,slot,key);
    };
    std::array<std::int16_t,139> selectedParts;
    for(unsigned slot=0;slot<selectedParts.size();++slot)selectedParts[slot]=partIndex(slot);
    car::NativeVehicleDecals decals;
    if(!car::BuildVehicleDecalTextures(parts,selectedParts,decals,error) ||
       !car::LoadVehicleDecalTextures(".",decals,next->selectedTextures,error))return false;
    std::vector<std::pair<unsigned,unsigned>> lightAliases;
    if(!car::BuildVehicleLightTextureAliases(parts,ride.model,selectedParts,lightAliases,error))return false;
    for(const auto& [source,replacement]:lightAliases)next->textureAliases[source]=replacement;
    const auto partsReady=std::chrono::steady_clock::now();
    struct SelectedModel {unsigned key,slot;};
    std::vector<SelectedModel> selectedModels;
    auto& selectedGeometry=next->selectedGeometry;
    const auto selectedModel=[&](unsigned key) {
        // Shared archives override the already loaded base car in manifest
        // order. Base models keep the same background owner as stock views.
        if(const auto* model=selectedGeometry.Find(key))return model;
        return background.Car().Find(key);
    };
    if(selectedRide) {
        if(!next->selectedTextures.Load(background.CarTexturePath(),error)) return false;
        for(unsigned slot=0;slot<76;++slot) {
            if(slot==43 || (slot>=46 && slot<=51)) continue;
            auto key=parts.ModelKey(partIndex(slot),0,1-next->carLod);
            if(!key)key=parts.ModelKey(partIndex(slot),0,0);
            if(!key) continue;
            if(slot<70 && slot!=66 && slot!=67 && slot!=24 && slot!=34 && std::any_of(selectedModels.begin(),selectedModels.end(),
                [&](const auto& model){return model.key==key;})) continue;
            selectedModels.push_back({key,slot});
        }
        const auto complete=[&] {
            return std::all_of(selectedModels.begin(),selectedModels.end(),
                [&](const auto& model){return selectedModel(model.key)!=nullptr;});
        };
        if(!complete()) {
            std::vector<unsigned> selectedKeys;
            for(const auto& model:selectedModels)selectedKeys.push_back(model.key);
            std::ifstream bundles(::nfs::platform::BundledAssetPath("manifests/race-vehicle-bundles.txt"));
            if(!bundles) return Fail(error,"cannot open shared garage vehicle bundles");
            std::string line;
            while(std::getline(bundles,line)) {
                std::istringstream row(line);std::string geometry,texture;
                if(!(row>>geometry) || geometry.starts_with('#')) continue;
                if(!(row>>texture)) return Fail(error,"invalid shared garage vehicle bundle");
                file::ResourceBundle shared;
                if(!shared.Read(geometry,error) ||
                   !selectedGeometry.RegisterBundle(shared.Bytes(),error,selectedKeys) ||
                   !next->selectedTextures.Load(texture,error) ||
                   !MaterialChunks(shared.Bytes(),0,next->materials,error,&next->materialAlpha)) return false;
                if(complete()) break;
            }
        }
        // Rebuild755800 leaves absent authored solids empty and borrows the
        // front tire/brake only when the corresponding rear solid is absent.
        std::erase_if(selectedModels,[&](const auto& model){return !selectedModel(model.key);});
        for(const auto pair:{std::pair{66u,67u},std::pair{24u,34u}}) {
            const auto front=std::find_if(selectedModels.begin(),selectedModels.end(),[&](auto model){return model.slot==pair.first;});
            const bool rear=std::any_of(selectedModels.begin(),selectedModels.end(),[&](auto model){return model.slot==pair.second;});
            if(front!=selectedModels.end() && !rear)selectedModels.push_back({front->key,pair.second});
        }
    } else {
        // The startup preset uses the same authored holder solids as owned rides.
        for(unsigned slot=70;slot<76;++slot) {
            auto key=parts.ModelKey(partIndex(slot),0,1-next->carLod);
            if(!key)key=parts.ModelKey(partIndex(slot),0,0);
            if(key && selectedModel(key))selectedModels.push_back({key,slot});
        }
    }
    const auto geometryReady=std::chrono::steady_clock::now();
    const auto paintPart=partIndex(76);
    const auto paintKey=parts.TaggedValue(paintPart,0x6ba02c05u);
    const auto paint=next->materials.find(paintKey);
    if(paint==next->materials.end()) return Fail(error,"missing stock vehicle paint material");
    // CarViewRenderer 74EA26 replaces this authored placeholder with the
    // selected ride's tagged paint owner (CarRenderInfoConstruction 7600DC).
    next->materials[0xd6d6080au]=paint->second;
    const auto windowTint=next->materials.find(parts.TaggedValue(partIndex(131),0x6ba02c05u));
    if(windowTint!=next->materials.end())next->materials[0x471a1dcau]=windowTint->second;
    const auto rimPaint=next->materials.find(parts.TaggedValue(partIndex(78),0x6ba02c05u));
    if(rimPaint!=next->materials.end())for(unsigned key:{0x22719fa9u,0xfd102a92u,0x12049251u})next->materials[key]=rimPaint->second;
    const std::array<int,4> swatches{partIndex(79),partIndex(80),partIndex(81),partIndex(82)};
    car::NativeVehicleSkin skin;
    std::vector<unsigned> pixels;
    const render::TextureAsset* skinTarget=nullptr;
    if(!car::ResolveVehicleSkinTarget(parts,ride.model,partIndex(77),next->selectedTextures,&textures,skinTarget,error))return false;
    if(!car::ComposeVehicleSkin(parts,paintPart,partIndex(77),swatches,
            background.CarGeometryPath().parent_path()/"VINYLS.BIN",ride.model,
            skinTarget,skin,pixels,error))return false;
    if(skin.key){
        if(graphics::native::CreateImage(window.Device(),{{skin.width,skin.height},gpu::Format::BGRA8,1},&next->skin.value)<0 ||
           graphics::native::UploadImage(next->skin.value,0,pixels.data(),skin.width*4,unsigned(pixels.size()*4))<0)
            return Fail(error,"cannot upload garage vehicle skin");
        next->skinKey=skin.key;
        if(!BindSkinAliases(next->skinKey,next->textureAliases,error))return false;
    }
    if(selectedRide) {
        // This garage owner keeps every CPU texture for skin composition and
        // archive precedence. Only resources used by the selected parts reach
        // the device; runtime light replacement belongs to vehicleOnly views.
        std::vector<unsigned> textureKeys;
        const auto useTexture=[&](unsigned key) {
            if(const auto alias=next->textureAliases.find(key);alias!=next->textureAliases.end())key=alias->second;
            if(next->selectedTextures.Find(key) &&
               std::find(textureKeys.begin(),textureKeys.end(),key)==textureKeys.end())textureKeys.push_back(key);
        };
        for(const auto& selected:selectedModels)if(const auto* model=selectedModel(selected.key)) {
            for(const auto key:model->textureKeys)useTexture(key);
            for(const auto key:model->lightmapKeys)useTexture(key);
        }
        for(const auto& alias:next->textureAliases)useTexture(alias.first);
        for(unsigned key:car::VehicleDecalTextureKeys(decals))useTexture(key);
        for(const auto& group:next->worldEmitters.Groups())for(const auto& emitter:group.emitters)
            useTexture(Word(emitter.data.data()+0x98));
        useTexture(next->windowReflectionKey);
        useTexture(next->windowReflectionFallbackKey);
        for(const auto key:textureKeys)
            if(!next->selectedTextures.EnsureImage(window.Device(),key,error))return false;
        LogInfo("Native garage selected textures uploaded %u of %u authored images",
            unsigned(textureKeys.size()),unsigned(next->selectedTextures.Textures().size()));
    }
    if(!selectedRide)for(unsigned key:car::VehicleDecalTextureKeys(decals))
        if(!next->selectedTextures.EnsureImage(window.Device(),key,error))return false;
    const auto skinReady=std::chrono::steady_clock::now();
    // Consume the original 7A96C0 placement owner: it supplies the garage
    // heading, ground clearance and both wheel banks from the ecar rows.
    StockPose poseRuntime;
    poseRuntime.garageType=background.GarageType();
    for(unsigned i=0;i<20;++i) poseRuntime.rows[i]=attributes.Word(ecar->base+i*4);
    if(!ReadAxleDeltas(attributes,*ecar,poseRuntime.axleDeltas,error)) return false;
    unsigned position[4]{},bodyWords[16]{},wheelWords[4][16]{},brakeWords[4][16]{};
    volatile int selection=0;
    volatile unsigned pending=0,blocked=0,zero=0,refused=0,firstFlag=0,secondFlag=0;
    const volatile float wheelDegrees=21.6723f; // data_00905E20 startup steering.
    UpdateCarDisplayPoseNative({selection,position,bodyWords,wheelWords,brakeWords,
        refused,firstFlag,secondFlag},blocked,poseRuntime,{pending,zero,zero,wheelDegrees});
    Matrix body;
    std::memcpy(body.data(),bodyWords,64);
    std::memcpy(body.data()+12,position,12);
    next->garageBody=body;
    if(!attributes.Range(ecar->base,0x120)) return Fail(error,"truncated garage wheel render layout");
    const auto value=[&](unsigned offset) { return std::bit_cast<float>(attributes.Word(ecar->base+offset)); };
    const auto reflectedBody=NativeGarageReflectedBody(body,value(0xf4));
    Matrix inverseBody;
    graphics::MatrixInverse(inverseBody.data(),nullptr,body.data());
    next->reflection=Product(inverseBody,reflectedBody);
    next->garageReflection=true;
    // ResolveWheelRadii (76018C) uses the front marker for an absent rear one.
    float markerY=0;
    const auto* tire=background.Car().Find(std::string(background.CarResourceName())+"_KIT00_FRONT_TIRE_A");
    if(tire) for(const auto& marker:tire->markers)
        if(Word(marker.data())==0xa4ccd4acu) markerY=Float(marker.data()+0x44);
    std::array<Matrix,4> wheels,brakes;
    for(unsigned i=0;i<4;++i) {
        Matrix wheel;std::memcpy(wheel.data(),wheelWords[i],64);
        Matrix brake;std::memcpy(brake.data(),brakeWords[i],64);
        // 74EF4A..74F2A7 removes the pose's lateral translation: the
        // separate axle frame owns it. Model vertices span +Y from the
        // outer face, rather than being centred at the wheel position.
        const unsigned axle=i/2;
        const float width=value(0xdc+i*4)*value(0x58+axle*4);
        const float widthScale=width/std::bit_cast<float>(0x3e666666u);
        const float radiusScale=value(0x1c+i*16)/std::bit_cast<float>(0x3ea3d70au);
        const float pivotY=width*0.5f;
        const float cornerY=value(0x14+i*16);
        const float camber=value(axle==0?0xf0:0xf8);
        Matrix pivot=identity,axleFrame=identity;
        pivot[0]=pivot[10]=radiusScale;
        pivot[5]=widthScale;
        pivot[13]=-pivotY;
        axleFrame[13]=cornerY+(cornerY>0?-pivotY:pivotY);
        axleFrame[14]=-camber*0.03f;
        wheel[13]=brake[13]=0;
        // TiltWheelFrame (74F4EF) rotates only the basis, retaining XYZ.
        const auto tilt=[&](Matrix& pose) {
            const float x=pose[12],z=pose[14];
            pose[12]=pose[14]=0;
            int angle=static_cast<int>(camber*65536.0f)/360;
            if(i==1 || i==2) angle=-angle;
            math::eRotateX(pose.data(),pose.data(),static_cast<unsigned>(angle));
            pose[12]=x;pose[14]=z;
        };
        tilt(wheel);tilt(brake);
        Matrix side=identity;
        // Original front-left/rear-left are indices 0/3 (positive Y).
        if(i==0 || i==3) side[0]=side[5]=-1;
        wheels[i]=Product(Product(Product(Product(pivot,side),wheel),axleFrame),body);
        Matrix brakePivot=identity;
        if(markerY!=0) brakePivot[13]=markerY*widthScale-pivotY;
        // Brakes reflect Y only (74FE1A), unlike the tire's half turn.
        side[0]=1;
        brakes[i]=Product(Product(Product(Product(brakePivot,side),brake),axleFrame),body);
    }
    // Rebuild755800 caches markers on the selected base solid.
    // SubmitAccessories 74ED84 applies them before the body transform.
    const auto accessoryFrame=[&](unsigned slot) {
        Matrix frame=identity;
        if(slot!=44 && slot!=62) return frame;
        const auto* base=selectedModel(parts.ModelKey(partIndex(0),0,0));
        if(!base || (slot==44 && !parts.AttachmentLevel(partIndex(44)))) return frame;
        unsigned key=slot==44?0xc93b73fdu:0x90c81258u;
        if(slot==44 && parts.TaggedValue(partIndex(44),0x09163fa0u))
            for(const auto& marker:base->markers) if(Word(marker.data())==0xf0a9f3cfu) key=0xf0a9f3cfu;
        for(const auto& marker:base->markers) if(Word(marker.data())==key)
            std::memcpy(frame.data(),marker.data()+0x10,64);
        return frame;
    };
    unsigned carModels=0;
    if(selectedRide) for(const auto& selected:selectedModels) {
        const auto* model=selectedModel(selected.key);
        std::vector<Matrix> instances;
        if(selected.slot==66) instances={wheels[0],wheels[1]};
        else if(selected.slot==67) instances={wheels[2],wheels[3]};
        else if(selected.slot==24) instances={brakes[0],brakes[1]};
        else if(selected.slot==34) instances={brakes[2],brakes[3]};
        else instances={Product(accessoryFrame(selected.slot),body)};
        // CarViewRenderer 74E96A omits the two mirror slots in this pass.
        if(!next->Add(window.Device(),*model,std::move(instances),error,false,
            selected.slot!=33 && selected.slot!=42,selected.slot<70,
            selected.slot>=70?std::span<const std::pair<unsigned,unsigned>>(decals[selected.slot-70]):std::span<const std::pair<unsigned,unsigned>>{})) return false;
        ++carModels;
    }
    const std::string prefix=std::string(background.CarResourceName())+"_";
    for(const auto& model:background.Car().Models()) {
        if(selectedRide) break;
        if(!model.name.starts_with(prefix) || !model.name.ends_with("_A")) continue;
        const auto* selected=&model;
        if(!next->carLod) {
            auto lower=model.name;lower.back()='B';
            if(const auto* lod=background.Car().Find(lower))selected=lod;
        }
        const auto part=std::string_view(model.name).substr(prefix.size());
        if(part!="BASE_A" && !part.starts_with("KIT00_")) continue;
        if(part.find("DAMAGE")!=std::string_view::npos || part.find("DECAL")!=std::string_view::npos ||
           part.find("DRIVER")!=std::string_view::npos) continue;
        std::vector<Matrix> instances;
        if(part.find("FRONT_TIRE")!=std::string_view::npos)
            instances={wheels[0],wheels[1],wheels[2],wheels[3]};
        else if(part.find("FRONT_BRAKE")!=std::string_view::npos)
            instances={brakes[0],brakes[1]};
        else if(part.find("REAR_BRAKE")!=std::string_view::npos)
            instances={brakes[2],brakes[3]};
        else if(part.find("REAR_TIRE")!=std::string_view::npos)
            instances={wheels[2],wheels[3]};
        else instances={body};
        if(!next->Add(window.Device(),*selected,std::move(instances),error)) return false;
        ++carModels;
    }
    if(!selectedRide)for(const auto& selected:selectedModels) {
        if(!next->Add(window.Device(),*selectedModel(selected.key),{body},error,false,true,false,decals[selected.slot-70]))return false;
        ++carModels;
    }
    if(!carModels) return Fail(error,"no stock garage vehicle parts");
    next->camera.projectionBC=0.5f; next->camera.projectionC0=10000;
    next->platformLighting.SetSkyPhase(SkyPhase());
    if(state_ && !state_->models.empty()) {
        if(next->particlePlatformPath==state_->particlePlatformPath)
            next->worldEmitters=std::move(state_->worldEmitters);
        // 57F570 changes the platform without replacing GarageMain's mover.
        // Preserve its live transition when changing either the ride or garage.
        std::memcpy(&next->camera,&state_->camera,sizeof next->camera);
        auto& to=next->mover;const auto& from=state_->mover;
        to.mode=from.mode;to.unk_88=from.unk_88;
        to.pose=from.pose;to.eye=from.eye;to.from=from.from;to.to=from.to;
        to.rigValueRate=from.rigValueRate;to.firstChannelRate=from.firstChannelRate;
        to.headingRate=from.headingRate;to.damping=from.damping;to.oscillations=from.oscillations;
        to.elapsed=from.elapsed;to.duration=from.duration;
        next->cameraKey=state_->cameraKey;next->cameraActivation=state_->cameraActivation;
    }
    if(reuseEnvironment) {
        next->environment=std::move(state_->environment);
        next->borrowedEnvironment=nullptr;
    }
    if(selectedRide) {
        const auto ms=[](auto start,auto end){return std::chrono::duration<double,std::milli>(end-start).count();};
        LogInfo("Garage preview preparation: environment %.2f ms, platform %.2f ms, parts %.2f ms, geometry/textures %.2f ms, skin %.2f ms, meshes %.2f ms",
            ms(preparing,environmentReady),ms(environmentReady,platformReady),ms(platformReady,partsReady),
            ms(partsReady,geometryReady),ms(geometryReady,skinReady),ms(skinReady,std::chrono::steady_clock::now()));
    }
    LogInfo("Native garage uploaded %u platform models, %u stock car parts and %u light materials",
        platformCount,carModels,unsigned(next->materials.size()));
    state_=std::move(next); return true;
}

const camera::CameraFrame& NativeGarageRenderer::TreatmentCameraFrame() const {return state_->camera;}

bool NativeGarageRenderer::Render(platform::frontend::Window& window,
        const NativeFrontendBackground& background,float seconds,std::string& error,bool showVehicle,bool showcase) {
    auto& state=*state_;
    if(state.models.empty()) return Fail(error,"garage renderer is not initialized");
    if(state.cameraKey!=background.Camera().selectedKey) {
        // 7B9EA0 records a new collection even while posesPending prevents
        // it from replacing the angle-entry/final transition.
        if(!background.CameraCollectionBlocked()) background.Camera().Seed(state.mover);
        state.cameraKey=background.Camera().selectedKey;
    }
    if(state.cameraActivation!=background.CameraActivation()) {
        background.EntryCamera().Store(state.mover);
        background.FinalCamera().Seed(state.mover);
        const unsigned zeroStep=0;
        state.mover.UpdateArgument(zeroStep); // Activate_7A9D60 virtual slot +8.
        state.cameraActivation=background.CameraActivation();
    }
    state.showVehicle=showVehicle;
    // The persistent FE sky uses the same prepared frame clock as driving.
    state.platformLighting.Advance(time::NativeFrameElapsedSeconds());
    state.worldEmitters.Advance(seconds);
    state.garageReflection=background.GarageType()!=5;
    state.garageType=background.GarageType();
    // UpdateFrame_663D30 scales elapsed frame time by 1.5 in FE states 0..3
    // before AdvanceFrameAnimation_64A680 updates the camera bindings.
    const float cameraSeconds=static_cast<float>(static_cast<double>(seconds)*1.5);
    const unsigned step=std::bit_cast<unsigned>(cameraSeconds);
    const auto axes=window.TakeGarageInput();
    if(showcase){
        // GarageMainScreen::SeedInputAxes (7A2010) supplies signed PC counters.
        if(axes[0] || axes[1] || axes[2])state.mover.mode=camera::DampedPoseCameraMover::Mode::Spin;
        state.mover.headingRate=float(axes[0]);
        state.mover.firstChannelRate=float(axes[1]);
        state.mover.rigValueRate=float(axes[2])*-0.016f;
    }
    state.mover.UpdateArgument(step);
    render::SceneView scene{};scene.index=1;scene.camera=&state.camera;
    render::ViewProjectionPrefix projection{};
    render::ProjectionConfiguration configuration; configuration.extractFrustum=false;
    // Main view 1 deliberately starts with far=0 in Configure. Its caller
    // supplies the finite scene range; otherwise all meshes collapse to z=0.
    configuration.farOverride=state.camera.projectionC0;
    const int width=int(window.Width()),height=int(window.Height());
    render::ViewProjection::Configure(projection,scene,configuration,
        {ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360,width,height,width,height,width,height});
    Matrix view,viewProjection;
    std::memcpy(view.data(),&projection.view,64);
    std::memcpy(viewProjection.data(),&projection.viewProjection,64);
    if(!state.RenderShadow(window,view,error))return false;
    // FrameRenderer::PresentFrame (6E7220's tail) clears the next scene to
    // RGBA zero. Garage colour passes preserve that alpha with RGB writes;
    // PC filter pass 5 multiplies its OverBright input by the scene alpha.
    // Window::Begin's opaque black is for UI frames, so reset the garage
    // colour target as well as depth before submitting its scene.
    if(graphics::Clear(window.Device(),0,nullptr,3,0,1,0)<0) return Fail(error,"cannot clear garage scene");
    float eye[3];std::memcpy(eye,state.camera.unknown00+0x40,12);
    if(!RenderVehicle(window,{},view.data(),viewProjection.data(),eye,error)) return false;
    return state.RenderParticles(window.Device(),view,viewProjection,error);
}

void NativeGarageRenderer::SetVehicleLightTextures(std::span<const std::pair<unsigned,unsigned>> aliases) {
    SetVehicleTextureAliases(aliases);
}
void NativeGarageRenderer::SetVehicleTextureAliases(std::span<const std::pair<unsigned,unsigned>> aliases) {
    if(!state_)return;
    auto& state=*state_;bool changed=false;
    for(const auto& [source,replacement]:aliases){
        auto [entry,inserted]=state.textureAliases.emplace(source,replacement);
        if(inserted||entry->second!=replacement){entry->second=replacement;changed=true;}
    }
    if(!changed)return;
    // Replacement-table changes invalidate the resolved material texture in
    // CarTextureBinding::Select737E30. Keep the original mesh key as lookup.
    static constexpr const char* parameters[]{"diffusemap","normalmap","heightmap","specularmap","opacitymap"};
    for(auto& model:state.models)for(auto& owned:model.meshes){
        auto& mesh=*owned;if(mesh.platform)continue;
        for(unsigned slot=0;slot<mesh.source->textureSlots.size();++slot){
            const unsigned index=mesh.source->textureSlots[slot];
            if(index>=mesh.model->textureKeys.size())continue;
            const unsigned key=mesh.model->textureKeys[index];
            if(std::none_of(aliases.begin(),aliases.end(),[&](const auto& alias){return alias.first==key;}))continue;
            void* image=state.TextureImage(key);
            if(slot==0 && (mesh.source->shaderIndex==2 || mesh.source->shaderIndex==4))
                if(const auto* diffuse=state.Texture(key))mesh.BindSurface(*diffuse);
            for(auto* material:{mesh.material,mesh.xboxMaterial})if(material)TextureParameter(material,parameters[slot],image);
        }
    }
}
bool NativeGarageRenderer::SetVehicleModelVisibility(std::span<const std::uint8_t> visible,std::string& error){
    if(!state_||(!visible.empty()&&visible.size()!=state_->models.size()))return Fail(error,"incorrect vehicle visibility count");
    for(unsigned i=0;i<state_->models.size();++i)state_->models[i].visible=visible.empty()||visible[i]!=0;
    return true;
}
bool NativeGarageRenderer::RenderVehicleDepth(platform::frontend::Window& window,
        std::span<const Matrix> worlds,const Matrix& lightProjection,std::string& error){
    if(worlds.size()!=state_->models.size())return Fail(error,"incorrect vehicle shadow transform count");
    for(unsigned i=0;i<worlds.size();++i)state_->models[i].instances[0]=worlds[i];
    return state_->DrawShadowCasters(window.Device(),lightProjection)||Fail(error,"cannot render vehicle shadow depth");
}

bool NativeGarageRenderer::RenderVehicle(platform::frontend::Window& window,
        std::span<const car::NativeVehicleMatrix> worlds,const float* viewWords,
        const float* projectionWords,const float* eye,std::string& error) {
    return RenderVehicle(window, worlds, viewWords, projectionWords, eye, error, {});
}
bool NativeGarageRenderer::RenderVehicle(platform::frontend::Window& window,
        std::span<const car::NativeVehicleMatrix> worlds,const float* viewWords,
        const float* projectionWords,const float* eye,std::string& error,
        std::span<const car::NativeVehicleMatrix> skeletonPose,unsigned cameraOverlay) {
    return RenderVehicle(window,worlds,viewWords,projectionWords,eye,error,skeletonPose,cameraOverlay,0);
}
bool NativeGarageRenderer::RenderVehicle(platform::frontend::Window& window,
        std::span<const car::NativeVehicleMatrix> worlds,const float* viewWords,
        const float* projectionWords,const float* eye,std::string& error,
        std::span<const car::NativeVehicleMatrix> skeletonPose,unsigned cameraOverlay,unsigned drawFlags,void* environmentOverride) {
    if(drawFlags!=0&&drawFlags!=0x401u)return Fail(error,"unsupported native vehicle draw flags");
    auto& state=*state_;
    struct RestoreEnvironment {
        void*& target;void* saved;
        ~RestoreEnvironment(){target=saved;}
    } restoreEnvironment{state.borrowedEnvironment,state.borrowedEnvironment};
    if(environmentOverride)state.borrowedEnvironment=environmentOverride;
    if(state.models.empty() || !viewWords || !projectionWords || !eye)
        return Fail(error,"native vehicle frame is not initialized");
    if(!worlds.empty()) {
        if(worlds.size()!=state.models.size()) return Fail(error,"native vehicle pose count differs from solid count");
        for(unsigned i=0;i<worlds.size();++i) state.models[i].instances[0]=worlds[i];
    }
    Matrix view,viewProjection;
    std::memcpy(view.data(),viewWords,64);std::memcpy(viewProjection.data(),projectionWords,64);
    if(!state.RefreshVehicleFiltering(window.Device(),error))return false;
    const auto saved=graphics::GetPipelineState(window.Device());
    bool okay=true;
    // RenderState6CFCE0 initializes every fragment sampler. Xbox car effects
    // override min/mag/mip but inherit this anisotropy, including their fixed
    // point volume and linear shadow samplers (i686 WINDOW_REAR state).
    for(unsigned unit=0;unit<state.vehicleTextureUnits;++unit)
        if(graphics::SetSamplerProperty(window.Device(),unit,gpu::SamplerProperty::Anisotropy,
                state.vehicleFiltering.anisotropy)<0)
            return Fail(error,"cannot apply vehicle texture filtering default");
    // SceneRenderer's FE sequence: reflected cars (750980, non-null context),
    // authored translucent platform, then the ordinary cars. The floor's
    // original material blends over the reflected geometry in the same target.
    enum class Phase { Reflection, Platform, Vehicle };
    unsigned garageBias=0;
    render::SceneView garageBiasView{};
    if(!state.vehicleOnly) {
        garageBiasView.camera=&state.camera;
        const volatile float distance=math::Distance3(eye,state.garageBody.data()+12);
        const float bias=math::WithPrecision([&]<class Real>() {
            return float((Real(distance)-Real(0.1f))/Real(distance));
        });
        garageBias=std::bit_cast<unsigned>(bias);
    }
    const bool reflections=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::CarReflection)!=0;
    const bool shadowEnabled=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::ShadowDetail)!=0;
    for(const auto phase:{Phase::Reflection,Phase::Platform,Phase::Vehicle}) {
    if(phase!=Phase::Platform && !state.showVehicle)continue;
    if(phase==Phase::Reflection && (!state.garageReflection ||
       !platform::ReadNativeVideoDetail(platform::NativeVideoDetail::RoadReflection))) continue;
    constexpr unsigned vehicleOrder[]{0,1};
    const auto order=phase==Phase::Platform?std::span<const unsigned>(state.platformOrder):std::span<const unsigned>(vehicleOrder);
    for(unsigned layer:order) for(auto& model:state.models) for(const Matrix& instance:model.instances) {
        if(!model.visible)continue;
        const bool platform=!model.meshes.empty() && model.meshes.front()->platform;
        if(platform!=(phase==Phase::Platform)) continue;
        if(phase==Phase::Reflection && !model.reflect) continue;
        const Matrix lightingWorld=phase==Phase::Reflection?Product(instance,state.reflection):instance;
        Matrix world=lightingWorld;
        if(!state.vehicleOnly && phase==Phase::Vehicle) {
            // CarViewRenderer 74E6D0..74E7A0 biases the complete FE car
            // toward the camera after gathering its unmodified light rig.
            world[14]+=0.01f;
            render::ViewProjection::BiasPlacementForDepth(&garageBiasView,world.data(),garageBias);
        }
        const Matrix worldView=Product(world,view),wvp=Product(world,viewProjection);
        float inverse[16],eyeWorld[4]{},eyeLocal[4]{};
        std::memcpy(eyeWorld,eye,12);eyeWorld[3]=1;
        float determinant;
        if (state.vehicleOnly) graphics::MatrixInverse(inverse,&determinant,world.data());
        else {
            // FE frame-matrix publication uses 6BDE60 even for scaled geometry.
            // The transpose preserves the authored scale in the local eye vector.
            camera::InvertRigidTransform_6bde60(inverse,world.data());
            determinant=world[0]*(world[5]*world[10]-world[6]*world[9])
                -world[1]*(world[4]*world[10]-world[6]*world[8])
                +world[2]*(world[4]*world[9]-world[5]*world[8]);
        }
        graphics::Vec4Transform(eyeLocal,eyeWorld,inverse);
        std::array<render::NativeVehicleInstanceLights,2> instanceLights;
        for(auto& owned:model.meshes) {
            auto& mesh=*owned;
            if((platform?mesh.platformOrder:unsigned(mesh.transparent))!=layer || !okay) continue;
            struct MaterialSelection {
                State::Mesh& mesh;
                graphics::Material* pc;
                graphics::MaterialTechnique *ordinary,*shadow;
                MaterialSelection(State::Mesh& m,bool reflections):mesh(m),pc(m.material),ordinary(m.ordinaryTechnique),shadow(m.shadowTechnique) {
                    if(ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360&&m.xboxMaterial && reflections) {
                        m.material=m.xboxMaterial;
                        m.ordinaryTechnique=graphics::TechniqueAt(m.material,0);
                        // Xbox car shaders select shadow sampling through their uniform.
                        m.shadowTechnique=graphics::FindMaterialParameter(m.material,"ShadowMapEnabled")?m.ordinaryTechnique:nullptr;
                    }
                }
                ~MaterialSelection(){mesh.material=pc;mesh.ordinaryTechnique=ordinary;mesh.shadowTechnique=shadow;}
            } selection(mesh,reflections);
            // PC FE cars, including their floor reflection, preserve scene
            // alpha (the witnessed 6C68B0 car/window passes use RGB mask 7).
            // The Xbox main phase publishes RGBA 15 at ASI100316A5.
            const unsigned colourMask=mesh.platform||(!state.vehicleOnly&&
                ConfiguredGraphicsProfile()==GraphicsProfile::PC)?7u:15u;
            IntParameter(mesh.material,"ColorWriteMode",colourMask);
            IntParameter(mesh.material,"FEColorWriteFlag",colourMask);
            auto cull=gpu::CullMode::None;
            if(mesh.cullVehicleFaces) {
                if(state.vehicleOnly) {
                    // The driving model-to-simulation basis is left-handed.
                    cull=determinant<0?gpu::CullMode::Clockwise:gpu::CullMode::CounterClockwise;
                } else {
                    // 6C68B0 with tintMode=2: body flag18=0 selects CW;
                    // the brake's side reflection sets flag18 (74FE1A).
                    // 750980's floor reflection changes bit0, not flag18.
                    const bool sideFlipped=(determinant<0)!=(phase==Phase::Reflection);
                    cull=sideFlipped?gpu::CullMode::CounterClockwise:gpu::CullMode::Clockwise;
                }
            }
            IntParameter(mesh.material,"Cull_Mode",unsigned(cull));
            if(auto* handle=graphics::FindMaterialParameter(mesh.material,"WindowReflection");
               handle&&(!state.vehicleOnly||state.raceEnvironment)) {
                // 006D6017..006D6024 selects this exact texture hash;
                // 006D7401..006D7443 binds its native resource, not a cube.
                void* image=state.TextureImage(state.windowReflectionKey);
                // GetTextureInfo(key,1,0), 0050351A: a missing named map
                // uses the default record installed by 00502DF0..00502E03.
                if(!image)image=state.TextureImage(state.windowReflectionFallbackKey);
                if(!image||graphics::MaterialSetTexture(mesh.material,handle,image)<0){
                    okay=false;error="missing native garage WindowReflection texture";break;
                }
            }
            if(mesh.material==mesh.xboxMaterial) {
                // PublishXbox360ShadowParameters, ASI10032514/10035CDF:
                // material colour passes read the depth map with this bias.
                FloatParameter(mesh.material,"ShadowMapBias",-0.01f);
                FloatParameter(mesh.material,"ShadowMapScaleX",state.shadowWidth?1.f/state.shadowWidth:0);
                FloatParameter(mesh.material,"ShadowMapScaleY",state.shadowHeight?1.f/state.shadowHeight:0);
                if(state.vehicleOnly)TextureParameter(mesh.material,"EnvMapTex",state.borrowedEnvironment);
                // EnvironmentCube: 1 QRACE, 2 CAREER, 3/4 CSHOP, 5 CARLOT.
                const auto variant=state.profileEnvironmentTags.find(state.garageType);
                if(variant!=state.profileEnvironmentTags.end()) {
                    const auto cube=state.profileEnvironments.find(variant->second);
                    if(cube==state.profileEnvironments.end()){okay=false;error="console garage environment was not prepared";break;}
                    TextureParameter(mesh.material,"EnvMapTex",cube->second->value);
                }
            }
            if (mesh.format.skinned) {
                // PublishMatrixPalette6C7F50 gathers sixteen matrices through
                // the authored bone indices at mesh+1E before publication.
                std::array<Matrix, 16> palette;
                bool valid = true;
                for (unsigned index = 0; index < palette.size(); ++index) {
                    const unsigned bone = mesh.source->record[0x1e + index];
                    if (bone >= skeletonPose.size()) { valid = false; break; }
                    palette[index] = skeletonPose[bone];
                }
                auto* handle = graphics::FindMaterialParameter(mesh.material, "BlendMatrices");
                if (!valid || !handle || graphics::MaterialSetMatrixArray(
                    mesh.material, handle, palette.data(), unsigned(palette.size())) < 0) {
                    okay = false;
                    error = "missing native character matrix palette";
                    break;
                }
            }
            MatrixParameter(mesh.material,"WorldViewProj",wvp.data());
            MatrixParameter(mesh.material,"WorldView",worldView.data());
            MatrixParameter(mesh.material,"World",world.data());
            VectorParameter(mesh.material,"LocalEyePos",eyeLocal);
            if(!state.ApplyLighting(mesh,lightingWorld,view,window.Device(),instanceLights)) {
                okay=false;error="missing native garage Xbox lighting producer";break;
            }
            // PublishXbox360Parameters uses unit brightness for CCTV worldbone draws.
            if(mesh.format.skinned && cameraOverlay==3 && mesh.material==mesh.xboxMaterial)
                FloatParameter(mesh.material,"Brightness",1.f);
            bool fixedNoEnvironment=mesh.fixedNoEnvironment;
            if(!fixedNoEnvironment) {
                // 74E7FF excludes the mirrored 0x401 body from the shadow technique.
                const bool shadows=shadowEnabled && drawFlags!=0x401u &&
                    (state.shadowDepth.value||state.drivingShadowMap) && phase!=Phase::Reflection && !mesh.ordinaryOnly && mesh.shadowTechnique;
                auto* technique=shadows?mesh.shadowTechnique:mesh.ordinaryTechnique;
                if(!reflections && mesh.material==selection.pc && mesh.source->shaderIndex==4)
                    for(unsigned i=0;i<graphics::TechniqueCount(mesh.material);++i)
                        if(auto* candidate=graphics::TechniqueAt(mesh.material,i);
                           std::string_view(graphics::TechniqueName(candidate))=="car_no_env_fixed") {technique=candidate;fixedNoEnvironment=true;break;}
                if(technique&&graphics::SelectTechnique(mesh.material,technique)<0){okay=false;break;}
                IntParameter(mesh.material,"ShadowMapEnabled",shadows&&!fixedNoEnvironment);
            }
            if(state.shadowDepth.value||state.drivingShadowMap) {
                const auto shadow=Product(world,state.vehicleOnly?*state.drivingShadowProjection:state.shadowTextureProjection);
                MatrixParameter(mesh.material,"ShadowTransform",shadow.data());
            }
            if(fixedNoEnvironment) {
                Matrix inverseView,projection;
                graphics::MatrixInverse(inverseView.data(),nullptr,view.data());
                projection=Product(inverseView,viewProjection);
                graphics::SetSceneMatrix(window.Device(),graphics::SceneMatrix::World,0,world.data());
                graphics::SetSceneMatrix(window.Device(),graphics::SceneMatrix::View,0,view.data());
                graphics::SetSceneMatrix(window.Device(),graphics::SceneMatrix::Projection,0,projection.data());
            }
            unsigned passes=0;
            if(graphics::BeginMaterial(mesh.material,&passes,0)<0) {okay=false;break;}
            for(unsigned pass=0;pass<passes && okay;++pass) {
                if(graphics::BeginMaterialPass(mesh.material,pass)<0) {okay=false;break;}
                auto pipeline=graphics::GetPipelineState(window.Device());
                pipeline.depth.test=true;pipeline.depth.write=!mesh.transparent;
                pipeline.raster.cull=cull;
                pipeline.blend.colourMask=colourMask;
                pipeline.fragment.alphaCompare=(mesh.platform || mesh.source->shaderIndex==4) ?
                    gpu::Compare::Greater : gpu::Compare::GreaterEqual;
                const auto& source=*mesh.source;
                okay=graphics::SetPipelineState(window.Device(),pipeline)>=0 &&
                    graphics::SetVertexDeclaration(window.Device(),mesh.declaration.value)>=0 &&
                    graphics::SetStreamSource(window.Device(),0,model.buffers[source.vertexBuffer].value,0,mesh.format.stride)>=0 &&
                    graphics::SetIndices(window.Device(),model.indices.value)>=0 &&
                    graphics::SubmitIndexed(window.Device(),gpu::Primitive::Triangles,0,source.indexOffset,source.indexCount,mesh.minimum,mesh.vertices)>=0;
                okay=graphics::EndMaterialPass(mesh.material)>=0 && okay;
            }
            okay=graphics::EndMaterial(mesh.material)>=0 && okay;
        }
    }
    }
    okay=graphics::SetPipelineState(window.Device(),saved)>=0 && okay;
    if(!okay) return Fail(error,"cannot submit native garage geometry");
    if(ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360&&state.xboxMaterialCount&&!state.xboxMaterialsReported) {
        LogInfo("Native %s Xbox materials rendered: %u car/glass/reflect owners, authored light materials and current sky parameters, normal volume; full material profile remains %u",
            state.vehicleOnly?"world vehicle":"garage",state.xboxMaterialCount,unsigned(graphics::native::ActiveGraphicsProfile(window.Device())));
        state.xboxMaterialsReported=true;
    }
    return true;
}
}
