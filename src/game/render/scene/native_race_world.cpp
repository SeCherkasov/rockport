#include "game/render/scene/vehicle_effect_scale.h"
#include "game/math/transforms/transform.h"
#include "game/race/session/native_safehouse_zones.h"
#include "game/file/archives/resource_bundle.h"
#include "game/render/particles/native_pc_world_emitters.h"
#include "game/world/effects/native_skid_marks.h"
#include "game/world/collision/world_queries.h"
#include "game/sim/clock_storage.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/world/weather/native_pc_rain.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/math/quaternions/quaternion_math.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/vectors/vector_normalization.h"
#include "game/math/vectors/vector_arithmetic.h"
#include "core/hash.h"
#include "game/render/passes/xbox360_rearview_quad.h"
#include "game/render/postprocess/native_xbox_visual_treatment.h"
#include "game/math/vectors/vector_transform.h"
#include "platform/perf_capture.h"
#include "game/math/scalar/scalar_math.h"
#include "game/car/render/native_race_car_renderer.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/car/render/native_helicopter_renderer.h"
#include "game/render/scene/native_race_world.h"
#include "game/render/scene/native_world_reflect_techniques.h"
#include "game/render/scene/native_profile_geometry.h"
#include "game/render/resources/native_profile_textures.h"
#include "game/render/textures/texture_uv_animation.h"
#include "game/time/published_clock_ticks.h"
#include "game/render/lighting/native_sun_flare.h"
#include "game/render/scene/native_race_environment.h"
#include "game/render/scene/environment_map_camera.h"
#include "game/render/scene/environment_map_context.h"
#include "game/render/scene/scene_view.h"
#include "game/render/scene/view_projection.h"
#include "game/render/passes/postprocess_material_sink.h"
#include "game/render/postprocess/surface_filter_kernels.h"
#include "game/render/lighting/shadow_depth_native.h"
#include "game/camera/views/camera_frame.h"
#include "game/camera/views/frame_publication.h"
#include "game/render/resources/native_track_archive.h"
#include "game/world/collision/native_track_collision.h"
#include "game/frontend/engine/native_garage_platform.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/log.h"
#include "core/config.h"
#include "platform/native_frontend_window.h"
#include "platform/native_video_settings.h"
#include "platform/game_directory.h"
#include "platform/render.h"
#include "platform/render/materials.h"
#include "platform/render/native.h"
#include <algorithm>
#include <array>
#include <map>
#include <bit>
#include <cmath>
#include <cstring>
#include <limits>
#include <fstream>
#include <sstream>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace nfs::camera {void* InvertRigidTransform_6bde60(void*,const void*);}
namespace nfs::math {Calculation UMath_Normalize(float*);}
namespace nfs::render {
namespace {
namespace graphics=platform::render;
namespace gpu=graphics::gpu;
using Matrix=std::array<float,16>;
const Matrix identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
// TopologyElevation 726F60 maps eWorld XYZ to simulation (-Y,Z,X).
const Matrix sceneryToSimulation{0,0,1,0,-1,0,0,0,0,1,0,0,0,0,0,1};
const Matrix simulationToScenery{0,-1,0,0,0,0,1,0,1,0,0,0,0,0,0,1};
std::array<float,3> SceneryPoint(const float* point){return {point[2],-point[0],point[1]};}
Matrix RearViewMatrix(const float anchor[16]){
    // RearViewMirrorCameraMover476690: convert the live anchor to eWorld,
    // transpose its rotation, then rotate X/Y by quarter turns and Z by0.
    Matrix body,source,rotation,translation=identity,view;
    body.fill(0);body[15]=1;
    for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col)body[row*4+col]=anchor[row*4+col];
    graphics::MatrixMultiply(source.data(),sceneryToSimulation.data(),body.data());
    graphics::MatrixMultiply(body.data(),source.data(),simulationToScenery.data());
    for(unsigned row=0;row<4;++row)for(unsigned col=0;col<4;++col)rotation[row*4+col]=body[col*4+row];
    math::eRotateX(rotation.data(),rotation.data(),0x4000);
    math::eRotateY(rotation.data(),rotation.data(),0x4000);
    math::eRotateZ(rotation.data(),rotation.data(),0);
    const auto position=SceneryPoint(anchor+12);
    for(unsigned i=0;i<3;++i)translation[12+i]=-position[i];
    math::MultiplyMatricesBuffered(translation.data(),rotation.data(),view.data());
    // Original offset8EE2B0..B8 is(0,.5,0) in VIEW coordinates.
    view[13]=math::StoreCalculation32(math::Calculation(.5f)+view[13]);
    return view;
}
unsigned Word(const void* p){unsigned value;std::memcpy(&value,p,4);return value;}
bool Fail(std::string& error,std::string text){error=std::move(text);return false;}
void MatrixParameter(graphics::Material* m,const char* name,const void* value){if(auto*p=graphics::FindMaterialParameter(m,name))graphics::MaterialSetMatrix(m,p,value);}
void VectorParameter(graphics::Material* m,const char* name,const float* value){if(auto*p=graphics::FindMaterialParameter(m,name))graphics::MaterialSetVector(m,p,value);}
void IntParameter(graphics::Material* m,const char* name,unsigned value){if(auto*p=graphics::FindMaterialParameter(m,name))graphics::MaterialSetInt(m,p,value);}
void FloatParameter(graphics::Material* m,const char* name,float value){if(auto*p=graphics::FindMaterialParameter(m,name))graphics::MaterialSetFloat(m,p,value);}
void TextureParameter(graphics::Material* m,const char* name,void* value){if(auto*p=graphics::FindMaterialParameter(m,name))graphics::MaterialSetTexture(m,p,value);}
// Publish6C68B0: sharp or marked surfaces bypass culling. The final blended
// branch also disables it for non-car formats (all formats owned here).
bool WorldSurfaceDoubleSided(const TextureAsset& surface){
    return surface.alphaTest==1 || (surface.surfaceFlags&2u)!=0 || surface.blendType!=0;
}
struct Format{const char* material;unsigned stride;bool normalMap;};
Format MeshFormat(unsigned shader){switch(shader){
case 0:return {"world",36,false};case 1:return {"worldreflect",60,true};
case 3:return {"worldnormalmap",60,true};case 5:return {"glossywindow",36,false};
case 6:return {"tree",36,false};case 7:return {"worldmin",24,false};
case 8:return {"worldnofog",36,false};case 17:return {"worldprelit",24,false};
case 19:return {"skybox",44,false};case 21:return {"skybox_cg",36,false};
case 30:return {"worldnormalmapnofog",60,true};default:return {};}}
struct Object{
    void* value=nullptr;
    ~Object(){if(value)graphics::ReleaseObject(value);}
    Object()=default;Object(Object&& v)noexcept:value(std::exchange(v.value,nullptr)){}
    Object& operator=(Object&& v)noexcept{if(value)graphics::ReleaseObject(value);value=std::exchange(v.value,nullptr);return *this;}
};
bool UploadBuffer(void* device,const void* bytes,std::size_t size,Object& out){
    if(!size||size>std::numeric_limits<unsigned>::max()||graphics::CreateBuffer(device,unsigned(size),false,&out.value)<0)return false;
    void* target=nullptr;
    if(graphics::MapBuffer(out.value,0,unsigned(size),&target,graphics::MapAccess::Write)<0)return false;
    std::memcpy(target,bytes,size);return graphics::UnlockBuffer(out.value)>=0;
}
Object Declaration(void* device,Format format){
    std::vector<graphics::VertexElement> elements;unsigned offset=0;
    const auto add=[&](unsigned count,unsigned semantic,unsigned index=0,bool colour=false){
        elements.push_back({{0,offset,unsigned(elements.size()),count,colour?gpu::VertexAttribute::Type::Byte:gpu::VertexAttribute::Type::Float,colour,colour},semantic,index});offset+=colour?4:count*4;};
    add(3,0);if(format.stride!=24)add(3,3);add(4,10,0,true);add(2,5);
    if(format.normalMap){add(2,5,1);add(4,6);}else if(format.stride==44)add(2,5,1);
    Object result;graphics::CreateVertexDeclaration(device,elements,&result.value);return result;
}
bool Visible(const NativeTrackInstance& instance,const float* matrix){
    // Homogeneous clip-space AABB rejection; no camera-axis conversion.
    unsigned common=63;
    for(unsigned corner=0;corner<8;++corner){float p[4],out[4];
        for(unsigned axis=0;axis<3;++axis)
            p[axis]=(corner&(1u<<axis))?instance.maximum[axis]:instance.minimum[axis];
        p[3]=1;
        graphics::Vec4Transform(out,p,matrix);unsigned mask=0;
        if(out[0]<-out[3])mask|=1;
        if(out[0]>out[3])mask|=2;
        if(out[1]<-out[3])mask|=4;
        if(out[1]>out[3])mask|=8;
        if(out[2]<0)mask|=16;
        if(out[2]>out[3])mask|=32;
        common&=mask;
    }
    return common==0;
}
// Measure_729060 uses the leaf centre even for identity geometry placements.
int SceneryScore(const NativeTrackInstance& instance,const std::array<float,3>& eye,
                 const std::array<float,3>& direction,float scale,float& distance){
    const int measured=math::WithPrecision([&]<class Real> {
        const Real x=Real(instance.centre[0])-Real(eye[0]);
        const Real y=Real(instance.centre[1])-Real(eye[1]);
        const Real z=Real(instance.centre[2])-Real(eye[2]);
        const float radius=math::StoreCalculation32(Real(instance.radius)+Real(6));
        if(z*Real(direction[2])+y*Real(direction[1])+x*Real(direction[0]) < Real(-radius))return 0;
        const Real length=Real(std::sqrt(math::Calculation(x*x+y*y+z*z)));
        distance=math::StoreCalculation32(length);
        const float beyond=math::StoreCalculation32(length-Real(radius));
        return math::IntegerConversion::ToInt32(beyond>radius?Real(radius)/Real(beyond)*Real(scale):Real(scale));
    });
    if(measured<=1)return 0;
    return measured+((instance.flags&0x2000000u)?10:0);
}
bool MainViewDescriptor(unsigned flags,bool lowShadow){
    // ClassifyDrawSlots 6BFDD0 + Initialize4FAE40: player view, one player.
    constexpr unsigned listener=0x6012;
    if(flags&(0x8000000u|0x40u))flags|=0x8000040u;
    if(((flags^0xffffff60u)&listener&0x80000ffu)!=0)return false;
    // ReportLeaf729120 excludes the low-detail shadow substitutes at the
    // port's high shadow tier. StuffScenery723FA0 selects the ordinary colour
    // descriptor when the flare/effect pass (982B9C) is zero.
    return (!(flags&0x100u)||lowShadow) && (!(flags&0x40000u)||(lowShadow&&(flags&0x100u)));
}
bool EnvironmentViewDescriptor(unsigned flags,bool lowShadow){
    // ClassifyDrawSlots6BFDD0: high world detail reflection listener1000;
    // Initialize4FAE40 adds the cube-view and environment exclusion bits.
    constexpr unsigned listener=0x8001152;
    if(flags&(0x8000000u|0x40u))flags|=0x8000040u;
    return ((flags^0xffffff60u)&listener&0x80000ffu)==0 &&
        (!(flags&0x100u)||lowShadow) && (!(flags&0x40000u)||(lowShadow&&(flags&0x100u)));
}
bool RoadViewDescriptor(unsigned flags,bool lowShadow){
    // ClassifyDrawSlots6BFDD0: view4's listener800; Initialize4FAE40 adds
    // the environment exclusion bits. Render(request8) rejects descriptor80.
    constexpr unsigned listener=0x8000850;
    if(flags&(0x8000000u|0x40u))flags|=0x8000040u;
    return ((flags^0xffffff60u)&listener&0x80000ffu)==0 && !(flags&0x80u) &&
        (!(flags&0x100u)||lowShadow) && (!(flags&0x40000u)||(lowShadow&&(flags&0x100u)));
}
struct SceneryViewLod {int minimumScore=0x12;unsigned slot=~0u;};
SceneryViewLod SelectSceneryViewLod(bool reflection,bool roadReflection,unsigned flags) {
    // ReportLeaf729120's listener mask1800 covers both cube1000 and
    // planar800 views. A planar target must not borrow the main-view LOD.
    if(!reflection && !roadReflection)return {};
    return {0x20,(flags&0x80u)?2u:(flags&0x1000100u)?0u:3u};
}
}
struct NativeRaceWorld::State {
    bool firstViewAfterLoad=true;
    struct Mesh{
        graphics::Material* material=nullptr;
        graphics::Material* xboxRoad=nullptr;
        graphics::MaterialTechnique* ordinaryTechnique=nullptr;
        graphics::MaterialTechnique* shadowTechnique=nullptr;
        std::array<std::vector<graphics::MaterialTechnique*>,2> worldReflectChoices;
        bool sorted=false,xboxSorted=false;
        bool doubleSided=false,xboxDoubleSided=false;
        void* declaration=nullptr;
        const SolidMesh* source=nullptr;Format format{};unsigned minimum=0,vertices=0;
        NativeProfileGeometry xboxGeometry;
        bool xboxResourcesPending=false;
        bool xboxTransparent=false;
        bool transparent=false,sky=false;
        TextureUvAnimation uvAnimation, xboxUvAnimation;
        unsigned Stage(bool xbox=false) const { return sky?0u:(xbox&&xboxRoad?xboxTransparent:transparent)?2u:1u; }
        ~Mesh(){if(xboxRoad)graphics::ReleaseMaterial(xboxRoad);if(material)graphics::ReleaseMaterial(material);}
    };
    struct Model{
        const SolidModel* source=nullptr;
        std::vector<Object> buffers;Object indices;
        std::vector<std::unique_ptr<Mesh>> meshes;
        std::vector<void*> textureImages;
        bool profileTexturesPrepared=false;
        std::array<bool,2> shadowCaster{};
        unsigned stageMask=0;
    };
    struct ShadowSurface { const TextureAsset* record;void* image;unsigned shader; };
    ShadowSurface ResolveShadowSurface(const Model& model,const Mesh& mesh,bool xbox) {
        const unsigned slot=mesh.source->textureSlots[0];
        const unsigned baseline=slot<model.source->textureKeys.size()?model.source->textureKeys[slot]:0;
        const bool overlay=xbox&&mesh.xboxRoad&&geometryOverlayReady;
        const unsigned key=overlay?mesh.xboxGeometry.textureKeys[0]:baseline;
        const auto* record=archive.Textures().Find(baseline);
        void* image=archive.Textures().Image(baseline);
        if(xbox&&mesh.xboxRoad&&model.profileTexturesPrepared) {
            record=profileTextures.Resolve(key,record,archive.Textures());
            image=profileTextures.Image(key,baseline,archive.Textures());
        }
        return {record,image,overlay?mesh.xboxGeometry.shader:mesh.source->shaderIndex};
    }
    static bool ShadowStream(unsigned shader) {
        return shader==0||shader==1||shader==3||shader==5||shader==6;
    }
    bool CanMergeShadow(const Model& model,bool xbox) {
        return !model.meshes.empty()&&std::all_of(model.meshes.begin(),model.meshes.end(),[&](const auto& owned){
            if(xbox&&owned->xboxResourcesPending)return false;
            const auto surface=ResolveShadowSurface(model,*owned,xbox);
            return ShadowStream(surface.shader)&&surface.record&&surface.record->alphaTest!=1;
        });
    }
    NativeTrackArchive archive;
    struct SafehouseMarker {
        unsigned collection=0;
        NativeTrackInstance instance;
        bool eligible=false,resident=false,shown=false;
    };
    SolidArchive safehouseGeometry;
    const SolidModel* safehouseModel=nullptr;
    unsigned safehouseEmitter=0;
    std::vector<SafehouseMarker> safehouseMarkers;
    bool LoadSafehouseModel(std::string& error) {
        std::ifstream manifest(platform::BundledAssetPath("manifests/safehouse-world-icon.txt"));
        std::string path;unsigned key=0;
        if(!(manifest>>path>>std::hex>>key>>safehouseEmitter))return Fail(error,"invalid safehouse world icon descriptor");
        file::ResourceBundle bundle;
        if(!bundle.Read(root/path,error)||!safehouseGeometry.RegisterBundle(bundle.Bytes(),error,{&key,1}))return false;
        safehouseModel=safehouseGeometry.Find(key);
        if(!safehouseModel)return Fail(error,"missing safehouse world icon model");
        sceneryDirty=true;
        return true;
    }
    bool safehouseResidencyDirty=false;
    bool UpdateSafehouseEmitters(std::string& error) {
        for(auto& marker:safehouseMarkers) {
            const bool resident=safehouseResidencyDirty?archive.IconSectionResident(marker.instance.section):marker.resident;
            const bool show=marker.eligible&&resident;
            if(show==marker.shown&&resident==marker.resident)continue;
            if(!worldEmitters.SetWorldIcon(fxAttributes.image,reinterpret_cast<std::uintptr_t>(this),
                    marker.collection,safehouseEmitter,marker.instance.transform.data(),resident,show,error))return false;
            marker.resident=resident;
            marker.shown=show;
        }
        safehouseResidencyDirty=false;
        return true;
    }
    graphics::Material* worldReflectReference=nullptr;
    std::span<const graphics::assets::TechniqueDesc> worldReflectDescriptors;
    NativeWorldReflectTechniques worldReflectTechniques;
    NativeWorldReflectSequence worldReflectSequence;
    bool rearViewDrawing=false;
    bool PrepareWorldReflect(void* device,std::string& error) {
        if(worldReflectReference)return true;
        graphics::DeviceFeatures features;graphics::AdapterInfo adapter;
        if(graphics::DeviceCapabilities(device,&features)<0 || graphics::QueryAdapter(nullptr,0,&adapter)<0)
            return Fail(error,"cannot query worldreflect technique capabilities");
        for(const auto& owner:graphics::assets::Materials())if(owner.name=="worldreflect") {
            worldReflectDescriptors=owner.techniques;break;
        }
        if(worldReflectDescriptors.empty())return Fail(error,"missing PC worldreflect technique descriptors");
        graphics::Material* reference=nullptr;
        if(graphics::CreateNativeSceneMaterial(device,GraphicsProfile::PC,"worldreflect",&reference)<0)
            return Fail(error,"cannot create PC worldreflect capability owner");
        NativeWorldReflectTechniques::Policy policy;
        policy.vendor=adapter.vendorId;policy.device=adapter.deviceId;
        policy.advancedMaterials=features.advancedMaterials;
        // ShadowTargets::Create6D6F00 publishes mode1 only after the colour /
        // depth target pair succeeds. This native owner uses that same pair.
        policy.shadowMode=shadowDepth.value?1:0;
        worldReflectTechniques.Build(worldReflectDescriptors,policy,[&](unsigned index) {
            auto* t=NativeWorldReflectTechnique(reference,worldReflectDescriptors,int(index),false);
            return t && graphics::ValidateMaterialTechnique(reference,t)==0;
        });
        worldReflectSequence.selected=worldReflectTechniques.Initial();
        if(worldReflectSequence.selected<0) {
            graphics::ReleaseMaterial(reference);
            return Fail(error,"no supported PC worldreflect technique");
        }
        worldReflectReference=reference;
        return true;
    }
    NativeProfileTextures profileTextures;
    bool modelsPreparedForXbox=false;
    bool geometryOverlayReady=false;
    bool geometryDeltaReported=false;
    world::NativeSceneryPhysics sceneryPhysics;
    world::NativeSkidMarks skids;
    struct SkidHistory {
        std::array<std::array<float,3>,4> position{};
        bool drawn=false;
        float nearest=1000000.f;
    };
    std::unordered_map<std::uintptr_t,SkidHistory> skidHistory;
    graphics::Material* skidMaterial=nullptr;
    Object skidDeclaration;
    unsigned skidTexture=0;
    bool LoadSkids(std::string& error) {
        std::ifstream input(platform::BundledAssetPath("manifests/skid-marks.txt"));
        std::string kind,name;
        if(!input || !(input>>kind>>name) || kind!="texture")return Fail(error,"invalid skid-marks.txt texture binding");
        skidTexture=frontend::native::NativePackageRegistry::NameHash(name);return true;
    }
    bool RenderSkids(void* device,const float* view,const float* vp,const float* eye,float projectionScale,std::string& error) {
        if(!skids.SetCount())return true;
        struct Context {const float* vp;std::array<float,3> eye,forward;float projection;};
        const auto forward=SceneryPoint(std::array<float,3>{view[2],view[6],view[10]}.data());
        Context context{vp,SceneryPoint(eye),forward,projectionScale};
        const world::NativeSkidMarks::View selection{&context,
            [](void* raw,const auto& low,const auto& high) {
                const auto& c=*static_cast<Context*>(raw);unsigned outside=63;
                for(unsigned corner=0;corner<8 && outside;++corner) {
                    float p[]{corner&1?high[0]:low[0],corner&2?high[1]:low[1],corner&4?high[2]:low[2],1},clip[4];
                    graphics::Vec4Transform(clip,p,c.vp);
                    outside&=(clip[0]<-clip[3])|((clip[0]>clip[3])<<1)|((clip[1]<-clip[3])<<2)|
                        ((clip[1]>clip[3])<<3)|((clip[2]<0)<<4)|((clip[2]>clip[3])<<5);
                }
                return outside==0;
            },
            [](void* raw,const auto& low,const auto& high) {
                const auto& c=*static_cast<Context*>(raw);
                // SegmentFalloff4FCB60 retains the two original F32 stores.
                return math::WithPrecision([&]<class Real>() {
                    const Real dx=Real(low[0])-high[0],dy=Real(low[1])-high[1],dz=Real(low[2])-high[2];
                    volatile float half=static_cast<float>(std::sqrt((dz*dz+dy*dy)+dx*dx)*Real(.5f));
                    const Real x=(Real(low[0])+high[0])*Real(.5f)-c.eye[0];
                    const Real y=(Real(low[1])+high[1])*Real(.5f)-c.eye[1];
                    const Real z=(Real(low[2])+high[2])*Real(.5f)-c.eye[2];
                    const Real along=(z*c.forward[2]+y*c.forward[1])+x*c.forward[0];
                    if(-Real(half)>along)return 0;
                    volatile float gap=static_cast<float>(std::sqrt((z*z+y*y)+x*x)-Real(half));
                    return math::IntegerConversion::ToInt32(gap>half?
                        Real(c.projection)/Real(gap)*Real(half):Real(c.projection));
                });
            },
            [](void* raw,const auto& point,float size) {
                const auto& c=*static_cast<Context*>(raw);
                return math::WithPrecision([&]<class Real>() {
                    const Real x=Real(point[0])-c.eye[0],y=Real(point[1])-c.eye[1],z=Real(point[2])-c.eye[2];
                    volatile float distance=static_cast<float>(std::sqrt((z*z+y*y)+x*x));
                    // This is the actual 72681D -> Scale4FCA80 argument order.
                    const Real value=Real(distance)*Real(.5f)<Real(size)?
                        Real(c.projection)/Real(size)*Real(distance):Real(c.projection)+c.projection;
                    return math::IntegerConversion::ToInt32(value);
                });
            },unsigned(sim::worldClockState.publishedTicks)};
        std::vector<world::NativeSkidMarks::Vertex> vertices;
        skids.BuildVertices(selection,vertices);if(vertices.empty())return true;
        if(!skidMaterial) {
            // SceneRenderer6DE300 selects shader17 = worldprelit.
            if(graphics::CreateMaterial(device,"worldprelit",nullptr,&skidMaterial)<0)
                return Fail(error,"cannot create skid worldprelit material");
            skidDeclaration=Declaration(device,{"worldprelit",24,false});
            if(!skidDeclaration.value)return Fail(error,"cannot create skid vertex declaration");
        }
        const auto* texture=ParticleTexture(skidTexture);
        if(!texture)return Fail(error,"missing authored skid texture");
        void* image=ParticleImage(device,skidTexture,error);if(!image)return false;
        frontend::native::PublishNativeGaragePlatformSurface(skidMaterial,*texture);
        MatrixParameter(skidMaterial,"WorldViewProj",vp);TextureParameter(skidMaterial,"diffusemap",image);
        IntParameter(skidMaterial,"BaseMinTextureFilter",unsigned(textureFiltering.minFilter));
        IntParameter(skidMaterial,"BaseMagTextureFilter",unsigned(textureFiltering.magFilter));
        IntParameter(skidMaterial,"BaseMipTextureFilter",unsigned(textureFiltering.mipFilter));
        IntParameter(skidMaterial,"BaseTextureFilterParam",textureFiltering.anisotropy);
        const auto saved=graphics::GetPipelineState(device);unsigned passes=0;
        if(graphics::BeginMaterial(skidMaterial,&passes,0)<0)return Fail(error,"cannot begin skid material");
        bool okay=true;
        for(unsigned pass=0;pass<passes && okay;++pass) {
            if(graphics::BeginMaterialPass(skidMaterial,pass)<0){okay=false;break;}
            auto pipeline=graphics::GetPipelineState(device);
            pipeline.depth.test=pipeline.depth.write=true;pipeline.blend.colourMask=7;pipeline.raster.cull=gpu::CullMode::None;
            okay=graphics::SetPipelineState(device,pipeline)>=0 &&
                graphics::SetVertexDeclaration(device,skidDeclaration.value)>=0 &&
                graphics::SubmitVertices(device,gpu::Primitive::Triangles,vertices.size(),vertices.data(),24)>=0;
            okay=graphics::EndMaterialPass(skidMaterial)>=0 && okay;
        }
        okay=graphics::EndMaterial(skidMaterial)>=0 && okay;
        okay=graphics::SetPipelineState(device,saved)>=0 && okay;
        return okay || Fail(error,"cannot submit native skid marks");
    }
    unsigned placementMask=0;
    attrib::NativeAttributeAccess fxAttributes;
    NativePcWorldEmitters worldEmitters;
    std::optional<std::vector<unsigned>> worldEffectSections;
    std::vector<NativeWorldEffectPlacement> residentWorldEffects;
    std::vector<world::NativeSceneryVisualEffect> namedEffects;
    bool FireEffect(const world::NativeSceneryVisualEffect& event,std::string& error,
                    const std::array<float,3>& sourceVelocity={}) {
        const auto& image=fxAttributes.image;
        const auto* effect=image.Find(0xebcee74cu,HashString(event.name.c_str()));
        if(!effect)return true;
        const auto range=fxAttributes.Value(*effect,0x1a2f2b1bu);
        const auto position=SceneryPoint(event.position.data());
        const auto interest=collisionPositions.empty()?std::array<float,3>{streamed[0],streamed[1],streamed[2]}:
            SceneryPoint(collisionPositions.front().data()); // Primary participant, refreshed before each physics step.
        const auto distance=math::geometry::Distance3DRaw(position.data(),interest.data(),false);
        const float limit=image.Range(range,4)?std::bit_cast<float>(image.Word(range)):0.f;
        if(!event.target && image.Range(range,4) && distance>limit)return true;
        float heading[3];std::copy_n(event.heading.begin(),3,heading);
        const float magnitude=static_cast<float>(math::UMath_Normalize(heading));
        float curve[4]{0,1,0,0};const auto at=fxAttributes.Value(*effect,0xa9402c33u);
        if(image.Range(at,16))for(unsigned n=0;n<4;++n)curve[n]=std::bit_cast<float>(image.Word(at+n*4));
        const float value=math::CubicHorner(magnitude,curve[0],curve[1],curve[2],curve[3]);
        const float intensity=!(value<1.f)?1.f:value<0.f?0.f:value; // CubicClamped768960.
        if(!event.target && !(intensity>0))return true;
        const auto ref=fxAttributes.Value(*effect,0xaba86e60u);
        if(!image.Range(ref,12))return true;
        const unsigned group=image.Word(ref+4);
        float quaternion[4],rotation[16],transform[16];
        const float up[3]{0,1,0};
        if(event.target) {
            // WorldEffectConnection779460 uses eWorld Z as its emitter axis.
            const float axis[]{0,0,1};
            const auto direction=SceneryPoint(heading);
            world::BuildDeltaAxis_76c3e0(quaternion,axis,direction.data());
            math::QuaternionToAffine(quaternion,transform);
            std::copy_n(position.begin(),3,transform+12);transform[15]=1;
            const auto inherit=fxAttributes.Value(*effect,0x0099cb26u);
            const float scale=image.Range(inherit,4)?std::bit_cast<float>(image.Word(inherit)):0.f;
            auto velocity=SceneryPoint(sourceVelocity.data());
            for(float& component:velocity)component*=std::max(0.f,scale);
            return worldEmitters.SetNamed(image,event.owner,event.target,group,transform,
                distance<limit?intensity:0.f,velocity,error);
        }
        world::BuildDeltaAxis_76c3e0(quaternion,up,heading);
        math::QuaternionToAffine(quaternion,rotation);
        math::PermuteMatrixAxes(transform,rotation);
        std::copy_n(position.begin(),3,transform+12);transform[15]=1;
        return worldEmitters.AddOneShot(image,group,transform,intensity,error);
    }
    bool UpdateSceneryEffects(std::string& error) {
        for(const auto& event:sceneryPhysics.VisualEffects()) {
            if(!event.stop && !event.target) {
                if(!FireEffect(event,error))return false;
                continue;
            }
            // EffectCollection6F4660 reuses the (model,key) request while
            // the collection matches. Stopping lets existing particles drain.
            std::erase_if(namedEffects,[&](const auto& held){
                if(held.owner!=event.owner || (event.target && held.target!=event.target))return false;
                if(event.stop || held.name!=event.name)worldEmitters.StopNamed(held.owner,held.target);
                return true;
            });
            if(!event.stop)namedEffects.push_back(event);
        }
        for(auto it=namedEffects.begin();it!=namedEffects.end();) {
            Matrix source;
            std::array<float,3> velocity;
            if(!sceneryPhysics.EffectOwnerTransform(it->owner,source,velocity)) {
                worldEmitters.StopNamed(it->owner,it->target);
                it=namedEffects.erase(it);
                continue;
            }
            auto event=*it;
            if(event.local) {
                math::TransformPoint(it->position.data(),source.data(),event.position.data());
                math::TransformVector_401670(it->heading.data(),source.data(),event.heading.data());
            }
            if(!FireEffect(event,error,velocity))return false;
            ++it;
        }
        return true;
    }
    struct ParticleGpu {
        graphics::Material* material=nullptr;
        Object declaration,vertices,indices;
        ~ParticleGpu() { if(material) graphics::ReleaseMaterial(material); }
    } particleGpu;
    const TextureAsset* ParticleTexture(unsigned key) {
        if(const auto* texture=archive.Textures().Find(key))return texture;
        return sharedTextures?sharedTextures->Find(key):nullptr;
    }
    void* ParticleImage(void* device,unsigned key,std::string& error) {
        if(archive.Textures().Find(key)) {
            if(!archive.Textures().EnsureImage(device,key,error))return nullptr;
            return archive.Textures().Image(key);
        }
        // The frontend/race resource owner already uploads common authored FX textures.
        if(sharedTextures)if(void* image=sharedTextures->Image(key))return image;
        error="missing authored PC emitter texture "+std::to_string(key);
        return nullptr;
    }
    bool InitializeParticles(void* device,std::string& error) {
        if(particleGpu.material)return true;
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
        if(!UploadBuffer(device,indices.data(),sizeof(indices),particleGpu.indices))
            return Fail(error,"cannot create native PC particle indices");
        for(const auto& group:worldEmitters.Groups()) for(const auto& emitter:group.emitters) {
            const unsigned key=Word(emitter.data.data()+0x98);
            if(!ParticleTexture(key) || !ParticleImage(device,key,error))
                return Fail(error,"missing authored PC emitter texture "+std::to_string(key));
        }
        IntParameter(particleGpu.material,"ColorWriteMode",7);
        IntParameter(particleGpu.material,"Cull_Mode",unsigned(gpu::CullMode::None));
        IntParameter(particleGpu.material,"BaseMinTextureFilter",unsigned(textureFiltering.minFilter));
        IntParameter(particleGpu.material,"BaseMagTextureFilter",unsigned(textureFiltering.magFilter));
        IntParameter(particleGpu.material,"BaseMipTextureFilter",unsigned(textureFiltering.mipFilter));
        IntParameter(particleGpu.material,"BaseTextureFilterParam",textureFiltering.anisotropy);
        return true;
    }
    bool RenderParticles(void* device,const float* view,const float* viewProjection,std::string& error) {
        if(worldEmitters.Groups().empty())return true;
        if(!InitializeParticles(device,error))return false;
        const auto saved=graphics::GetPipelineState(device);
        MatrixParameter(particleGpu.material,"WorldViewProj",viewProjection);
        bool okay=true;
        std::vector<render::NativePcWorldEmitters::Vertex> vertices;
        for(const auto& group:worldEmitters.Groups()) for(const auto& emitter:group.emitters) {
            if(emitter.particles.empty() || !okay) continue;
            render::NativePcWorldEmitters::BuildVertices(emitter,view,vertices);
            void* destination=nullptr;
            const unsigned size=unsigned(vertices.size()*sizeof(vertices[0]));
            if(graphics::MapBuffer(particleGpu.vertices.value,0,size,&destination,graphics::MapAccess::Write)<0) {
                okay=false;break;
            }
            std::memcpy(destination,vertices.data(),size);
            if(graphics::UnlockBuffer(particleGpu.vertices.value)<0) {okay=false;break;}
            const unsigned key=Word(emitter.data.data()+0x98);
            void* image=ParticleImage(device,key,error);if(!image){okay=false;break;}
            TextureParameter(particleGpu.material,"diffusemap",image);
            frontend::native::PublishNativeGaragePlatformSurface(particleGpu.material,*ParticleTexture(key));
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
        return okay || Fail(error,"cannot submit native PC scenery particles");
    }

    world::NativeTrackCollision collision;
    NativeRaceEnvironment environment;
    world::NativePcRain rain;
    bool textureFilteringReady=false;
    unsigned textureFilteringLevel=~0u;
    gpu::SamplerDesc textureFiltering{};
    unsigned textureUnits=0;
    const TextureArchive* sharedTextures=nullptr;
    unsigned windowReflectionKey=0,windowReflectionFallbackKey=0;
    Object environmentTexture,environmentSnapshot;
    Object roadTexture,roadSurface,roadDepth,roadBlurTexture,roadBlurSurface,roadFallback;
    PostprocessShader roadFilter{};
    Object mirrorTexture,mirrorSurface,mirrorDepth;
    camera::CameraFrame mirrorFrame{};
    TextureArchive cubeMirrorTextures;
    unsigned cubeMirrorMask=0;
    graphics::Material* cubeMirrorMaterial=nullptr;
    Object shadowDepth,shadowDepthSurface,shadowColour,shadowColourSurface;
    graphics::Material* shadowMaterial=nullptr;
    std::array<std::array<graphics::Material*,2>,2> shadowAlphaMaterials{};
    Matrix shadowTextureProjection{},drivingShadowProjection{};
    unsigned shadowWidth=0,shadowHeight=0;
    bool shadowReported=false;
    unsigned shadowAlphaReportedProfiles=0;
    ~State(){if(worldReflectReference)graphics::ReleaseMaterial(worldReflectReference);if(skidMaterial)graphics::ReleaseMaterial(skidMaterial);if(cubeMirrorMaterial)graphics::ReleaseMaterial(cubeMirrorMaterial);if(shadowMaterial)graphics::ReleaseMaterial(shadowMaterial);for(auto& profile:shadowAlphaMaterials)for(auto* material:profile)if(material)graphics::ReleaseMaterial(material);if(roadFilter.material)graphics::ReleaseMaterial(roadFilter.material);}
    bool PrepareCubeMirror(void* device,std::string& error){
        if(cubeMirrorMaterial)return true;
        // Resource identity is external; load only the existing profile mask.
        if(!cubeMirrorMask){
            std::ifstream file(platform::BundledAssetPath("manifests/rear-view-mirror.txt"));
            if(!file)return Fail(error,"cannot open rear-view-mirror.txt");
            std::string line,path;unsigned key=0;
            while(std::getline(file,line)){
                std::istringstream row(line);std::string kind;row>>kind;
                if(kind.empty()||kind[0]=='#')continue;
                if(kind!="mask"||!path.empty()||!(row>>path>>std::hex>>key))return Fail(error,"invalid rear-view mirror binding");
            }
            if(path.empty())return Fail(error,"missing rear-view mirror mask binding");
            if(!cubeMirrorTextures.Load(platform::BundledAssetPath(path),error,key))return false;
            cubeMirrorMask=key;
        }
        if(!cubeMirrorTextures.EnsureImage(device,cubeMirrorMask,error))return false;
        graphics::Material* material=nullptr;
        if(graphics::CreateNativeXboxMaterial(device,"car",&material)<0)
            return Fail(error,"cannot prepare native Xbox rear-view material");
        graphics::MaterialTechnique* technique=nullptr;
        for(unsigned i=0;i<graphics::TechniqueCount(material);++i){
            auto* candidate=graphics::TechniqueAt(material,i);
            if(std::strcmp(graphics::TechniqueName(candidate),"rvm")==0){technique=candidate;break;}
        }
        const bool ready=technique && graphics::SelectTechnique(material,technique)>=0 &&
            graphics::FindMaterialParameter(material,"diffusemap") &&
            graphics::FindMaterialParameter(material,"EnvMapTex");
        if(!ready){graphics::ReleaseMaterial(material);return Fail(error,"missing authored Xbox rear-view phase");}
        cubeMirrorMaterial=material;return true;
    }
    bool CreateRoadTargets(void* device,std::string& error){
        // CreateReflectionTargets6BCDC0: white 1x1 when disabled, 320x240
        // otherwise; quality3 owns the independent separable-filter target.
        if(!roadFallback.value){
            if(graphics::CreateImage(device,{{1,1},gpu::Format::BGRA8},&roadFallback.value)<0)
                return Fail(error,"cannot create disabled road reflection texture");
            graphics::ImageMapping mapping{};
            if(graphics::MapTexture(roadFallback.value,0,&mapping,graphics::MapAccess::Write)<0)
                return Fail(error,"cannot map disabled road reflection texture");
            const unsigned white=0xffffffffu;std::memcpy(mapping.bits,&white,4);
            graphics::SubmitTextureWrite(roadFallback.value,0);
            if(graphics::UnlockTexture(roadFallback.value,0)<0)return Fail(error,"cannot initialize disabled road reflection texture");
        }
        if(!platform::ReadNativeVideoDetail(platform::NativeVideoDetail::RoadReflection))return true;
        if(!roadTexture.value &&
           (graphics::CreateImage(device,{{320,240},gpu::Format::BGRA8,1,1,1,true},&roadTexture.value)<0 ||
            graphics::GetTextureSurface(roadTexture.value,0,&roadSurface.value)<0 ||
            graphics::CreateSurface(device,{{320,240},gpu::Format::Depth24Stencil8,1,1,1,true},&roadDepth.value)<0))
            return Fail(error,"cannot create road reflection target");
        if(platform::ReadNativeVideoDetail(platform::NativeVideoDetail::RoadReflection)!=3 || roadFilter.material)return true;
        if(graphics::CreateImage(device,{{320,240},gpu::Format::BGRA8,1,1,1,true},&roadBlurTexture.value)<0 ||
           graphics::GetTextureSurface(roadBlurTexture.value,0,&roadBlurSurface.value)<0 ||
           graphics::CreateMaterial(device,"filter",nullptr,&roadFilter.material)<0)
            return Fail(error,"cannot create road reflection filter");
        roadFilter.prepare=[](PostprocessShader& shader){IntParameter(shader.material,"ColorWriteMode",15);};
        roadFilter.finish=[](PostprocessShader&){};
        roadFilter.weights=graphics::FindMaterialParameter(roadFilter.material,"FilterWeights");
        roadFilter.samples=graphics::FindMaterialParameter(roadFilter.material,"ColorWriteMode");
        roadFilter.alphaStates=graphics::FindMaterialParameter(roadFilter.material,"BlendState");
        for(unsigned i=0;i<4;++i){const auto name="FilterTexture"+std::to_string(i);roadFilter.textures[31+i]=graphics::FindMaterialParameter(roadFilter.material,name.c_str());}
        return true;
    }
    bool FilterRoad(void* device,std::string& error){
        // SurfaceFilterPasses::FilterPair6D4960, before the flare listeners.
        PostprocessMaterialState materials{};materials.device=device;materials.shaders[11]=&roadFilter;
        materials.restoredTarget=roadSurface.value;materials.restoredDepth=roadDepth.value;
        materials.restoredViewport={0,0,320,240,0,1};materials.flush=[](void*){};
        PostprocessMaterialSink sink(materials);PostprocessPassState pass{};pass.displayWidth=320;pass.displayHeight=240;
        graphics::SetPipelineProperty(device,gpu::PipelineProperty::DepthTest,0);
        graphics::SetPipelineProperty(device,gpu::PipelineProperty::DepthWrite,0);
        return (RenderTapPass(pass,sink,roadBlurSurface.value,roadTexture.value,4,SurfaceFilterKernels::HorizontalBlur(),0)>=0 &&
                RenderTapPass(pass,sink,roadSurface.value,roadBlurTexture.value,4,SurfaceFilterKernels::VerticalBlur(),0)>=0)
            || Fail(error,"cannot filter road reflection target");
    }
    bool CreateShadows(platform::frontend::Window& window,std::string& error){
        shadowHeight=ShadowResolution();
        if(!shadowHeight)return true;
        shadowWidth=std::clamp(unsigned(float(shadowHeight)*window.Width()/window.Height()*.75f),1u,16384u);
        auto* device=window.Device();
        if(!(graphics::CreateImage(device,{{shadowWidth,shadowHeight},gpu::Format::Depth24Stencil8,1,1,1,true},&shadowDepth.value)>=0 &&
                graphics::GetTextureSurface(shadowDepth.value,0,&shadowDepthSurface.value)>=0 &&
                graphics::CreateImage(device,{{shadowWidth,shadowHeight},gpu::Format::BGRA8,1,1,1,true},&shadowColour.value)>=0 &&
                graphics::GetTextureSurface(shadowColour.value,0,&shadowColourSurface.value)>=0 &&
                graphics::CreateMaterial(device,"shadow_map_mesh",nullptr,&shadowMaterial)>=0))
            return Fail(error,"cannot create driving shadow targets");
        // Separate semantic depth owners preserve the authored alpha texkill;
        // selecting a light phase must not mutate a streamed colour material.
        for(unsigned profile=0;profile<2;++profile)for(unsigned tree=0;tree<2;++tree)
            if(graphics::CreateNativeSceneMaterial(device,profile?GraphicsProfile::Xbox360:GraphicsProfile::PC,
                    tree?"treedepth":"worlddepth",&shadowAlphaMaterials[profile][tree])<0)
                return Fail(error,"cannot create scenery alpha shadow material");
        return true;
    }
    std::array<Object,6> environmentFaces,environmentDepth;
    // EnvironmentMapCamera reads only the original binding's first index
    // word. GPU surfaces stay in the native owner, outside packed records.
    std::array<int,6> environmentIndices{5,6,7,8,9,10};
    std::array<SceneView,24> environmentViews{};
    camera::CameraFrame environmentPrimary{};
    unsigned environmentTick=0;
    struct SceneryShadowDraws {unsigned total=0,alpha=0,firstTexture=0,firstShader=0;};
    bool RenderDetailedSceneryShadows(void* device,const float projection[16],SceneryShadowDraws& draws,std::string& error) {
        // 6E5152..6E51BC adds ordinary scenery to the merged mesh buffers.
        // At detail 2 the request is 0x200: only unbatched shadow descriptors
        // participate. A cutout in one part must not discard the whole model.
        if(platform::ReadNativeVideoDetail(platform::NativeVideoDetail::ShadowDetail)<2)return true;
        const unsigned profile=ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360;
        for(const auto& instance:instances) {
            if(!instance.physicsVisible || !(instance.flags&0x40300000u) ||
               ((instance.flags&0x40000u)&&!(instance.flags&0x100u)) || !Visible(instance,projection))continue;
            const auto found=models.find(instance.models[0]);
            if(found==models.end())continue;
            const Model& model=*found->second;
            if(!(instance.flags&0x40000000u)&&model.shadowCaster[profile])continue;
            Matrix wvp;graphics::MatrixMultiply(wvp.data(),instance.transform.data(),projection);
            for(const auto& owned:model.meshes) {
                const auto& mesh=*owned;
                if(profile&&mesh.xboxResourcesPending)continue;
                const auto surface=ResolveShadowSurface(model,mesh,profile!=0);
                if(!ShadowStream(surface.shader)||!surface.record)continue;
                const bool alpha=surface.record->alphaTest==1;
                auto* material=alpha?shadowAlphaMaterials[profile][surface.shader==6]:shadowMaterial;
                MatrixParameter(material,"WorldViewProj",wvp.data());
                if(alpha) {
                    // PC worlddepth/treedepth retain their own texkill. Xbox
                    // RenderLightAlphaTex uses record55!=2 and alphaMin=.5
                    // (ASI10031817/100324E8), with this resolved diffuse/UV0.
                    if(!surface.image)return Fail(error,"missing scenery alpha shadow diffuse: "+model.source->name);
                    graphics::ImageInfo info{};
                    if(graphics::GetTextureInfo(surface.image,0,&info)<0)
                        return Fail(error,"cannot query scenery alpha shadow diffuse");
                    frontend::native::PublishNativeGaragePlatformSurface(material,*surface.record);
                    if(profile&&surface.shader==6) {
                        IntParameter(material,"BaseAddressU",unsigned(gpu::AddressMode::Repeat));
                        IntParameter(material,"BaseAddressV",unsigned(gpu::AddressMode::Repeat));
                    }
                    IntParameter(material,"BaseMinTextureFilter",unsigned(textureFiltering.minFilter));
                    IntParameter(material,"BaseMagTextureFilter",unsigned(textureFiltering.magFilter));
                    IntParameter(material,"BaseMipTextureFilter",unsigned(textureFiltering.mipFilter));
                    TextureParameter(material,"diffusemap",surface.image);
                    IntParameter(material,"ShadowAlphaEnabled",surface.record->alphaTest!=2);
                    FloatParameter(material,"ShadowAlphaMin",.5f);
                    FloatParameter(material,"DiffuseMapWidth",float(info.size.width));
                    FloatParameter(material,"DiffuseMapHeight",float(info.size.height));
                    // Hardware depth mode keeps scenery out of the vehicle
                    // colour discriminator (6E5140/6E51C2: mask 0, then 1).
                    IntParameter(material,"ColorWriteMode",0);
                }
                unsigned passes=0;
                if(graphics::BeginMaterial(material,&passes,0)<0)return Fail(error,"cannot begin scenery detail shadow material");
                bool okay=true;
                for(unsigned pass=0;okay&&pass<passes;++pass) {
                    if(graphics::BeginMaterialPass(material,pass)<0){okay=false;break;}
                    auto pipeline=graphics::GetPipelineState(device);
                    pipeline.depth.test=pipeline.depth.write=true;pipeline.depth.compare=gpu::Compare::LessEqual;
                    pipeline.blend.enabled=pipeline.fragment.alphaTest=false;pipeline.blend.colourMask=alpha?0:15;
                    pipeline.raster.cull=gpu::CullMode::None;
                    const float scale=std::max(1.f,float(std::max(shadowWidth,shadowHeight))/3072);
                    pipeline.raster.depthBias=4*scale*5.960465e-8f;pipeline.raster.slopeBias=4*scale;
                    const auto& part=*mesh.source;
                    okay=graphics::SetPipelineState(device,pipeline)>=0&&graphics::SetIndices(device,model.indices.value)>=0&&
                        graphics::SetVertexDeclaration(device,mesh.declaration)>=0&&
                        graphics::SetStreamSource(device,0,model.buffers[part.vertexBuffer].value,0,mesh.format.stride)>=0&&
                        graphics::SubmitIndexed(device,gpu::Primitive::Triangles,0,part.indexOffset,part.indexCount,mesh.minimum,mesh.vertices)>=0;
                    if(okay) {
                        ++draws.total;
                        if(alpha) {
                            if(!draws.alpha){draws.firstTexture=surface.record->key;draws.firstShader=surface.shader;}
                            ++draws.alpha;
                        }
                    }
                    okay=graphics::EndMaterialPass(material)>=0&&okay;
                }
                okay=graphics::EndMaterial(material)>=0&&okay;
                if(!okay)return Fail(error,"cannot submit scenery detail shadow geometry");
            }
        }
        return true;
    }
    bool RenderSceneryShadow(platform::frontend::Window& window,const camera::CameraFrame& camera,const Matrix& sceneryView,
                             std::span<const DrivingShadowCaster> cars,std::string& error){
        auto* device=window.Device();
        const unsigned width=window.Width(),height=window.Height();
        if(!shadowDepth.value)return true;
        // 6E4649: aspect is 901AB8 (1), horizontal angle is 901AB4 (.75).
        const float lightAspect=1,angle=.75f,worldAspect=1,worldAngle=.5f,nearPlane=.01f,farPlane=50;
        const float horizontal=(4.f/3.f*height/width)/1.047485948f;
        ShadowFrustumSettings settings{lightAspect,angle,worldAspect,worldAngle,nearPlane,farPlane,horizontal};
        Frustum frustum;Matrix projection;
        BuildShadowFrustum(settings,camera,lightAspect,angle,projection.data(),frustum);
        std::vector<float> points(24);
        for(unsigned i=0;i<8;++i)std::copy_n(frustum.corners[i],3,points.begin()+3*i);
        // 6E49C9 gathers vehicle boxes within the light frustum. Keep distant
        // AI outside the fit so one racer cannot stretch the local map.
        std::vector<const DrivingShadowCaster*> local;
        Matrix drivingView,frustumVp;
        graphics::MatrixMultiply(drivingView.data(),simulationToScenery.data(),sceneryView.data());
        graphics::MatrixMultiply(frustumVp.data(),drivingView.data(),projection.data());
        for(const auto& caster:cars){
            const bool aircraft=caster.helicopter&&caster.aircraftPose&&caster.aircraftPivot;
            if(!aircraft&&(!caster.renderer||!caster.vehicle))continue;
            const auto& body=aircraft?*caster.aircraftPose:caster.vehicle->State().body;
            const auto extent=aircraft?caster.helicopter->HalfExtents(*caster.aircraftPivot):caster.vehicle->HalfExtents();
            NativeTrackInstance box{};
            for(unsigned axis=0;axis<3;++axis){box.minimum[axis]=-extent[axis];box.maximum[axis]=extent[axis];}
            Matrix clip;graphics::MatrixMultiply(clip.data(),body.data(),frustumVp.data());
            if(!Visible(box,clip.data()))continue;
            local.push_back(&caster);
            float corners[24];
            AppendShadowBoundsCorners(corners,box.minimum.data(),box.maximum.data());
            Matrix bodyView;graphics::MatrixMultiply(bodyView.data(),body.data(),drivingView.data());
            const auto offset=points.size();points.resize(offset+24);
            graphics::Vec3TransformCoordArray(points.data()+offset,12,corners,12,bodyView.data(),8);
        }
        auto direction=SceneryPoint(environment.SunDirection());
        if(ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360){
            direction[2]=std::max(.7f,direction[2]);
            graphics::Vec3Normalize(direction.data(),direction.data());
        }
        const float fitNear=20,offset=0,farScale=10,heightScale=10,widthScale=1.5f;
        const unsigned orthoWidth=0x40000000u,orthoHeight=0x3f800000u,orthoNear=0x3f000000u,orthoFar=0x40200000u;
        ShadowProjectionSettings fit{fitNear,offset,offset,farScale,heightScale,widthScale,orthoWidth,orthoHeight,orthoNear,orthoFar};
        ShadowProjectionResult light{};
        FitShadowProjection(fit,sceneryView.data(),direction.data(),points.data(),points.data()+points.size(),light);
        std::copy_n(light.textureProjection,16,shadowTextureProjection.begin());
        graphics::MatrixMultiply(drivingShadowProjection.data(),simulationToScenery.data(),shadowTextureProjection.data());
        if(graphics::SetRenderTarget(device,0,shadowColourSurface.value)<0 ||
           graphics::SetDepthSurface(device,shadowDepthSurface.value)<0 ||
           graphics::SetViewport(device,{0,0,shadowWidth,shadowHeight,0,1})<0 ||
           graphics::Clear(device,0,nullptr,7,0xff000000u,1,0)<0)return Fail(error,"cannot bind driving shadow depth pass");
        unsigned draws=0;
        const unsigned profile=ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360;
        for(const auto& instance:instances){
            if(!instance.physicsVisible||(instance.flags&0x40000000u)||!(instance.flags&0x300000u)||!Visible(instance,light.viewProjection))continue;
            const auto found=models.find(instance.models[0]);
            if(found==models.end()||!found->second->shadowCaster[profile])continue;
            const Model& model=*found->second;
            Matrix wvp;
            graphics::MatrixMultiply(wvp.data(),instance.transform.data(),light.viewProjection);
            MatrixParameter(shadowMaterial,"WorldViewProj",wvp.data());
            unsigned passes=0;
            if(graphics::BeginMaterial(shadowMaterial,&passes,0)<0)return Fail(error,"cannot begin driving shadow material");
            bool ok=true;
            for(unsigned pass=0;ok&&pass<passes;++pass){
                if(graphics::BeginMaterialPass(shadowMaterial,pass)<0){ok=false;break;}
                auto pipeline=graphics::GetPipelineState(device);
                pipeline.depth.test=pipeline.depth.write=true;pipeline.depth.compare=gpu::Compare::LessEqual;
                pipeline.blend.enabled=pipeline.fragment.alphaTest=false;pipeline.blend.colourMask=15;
                pipeline.raster.cull=gpu::CullMode::None;
                const float scale=std::max(1.f,float(std::max(shadowWidth,shadowHeight))/3072);
                pipeline.raster.depthBias=4*scale*5.960465e-8f;pipeline.raster.slopeBias=4*scale;
                ok=graphics::SetPipelineState(device,pipeline)>=0&&graphics::SetIndices(device,model.indices.value)>=0;
                for(const auto& mesh:model.meshes){
                    if(!ok)break;
                    const auto& part=*mesh->source;
                    ok=graphics::SetVertexDeclaration(device,mesh->declaration)>=0 &&
                       graphics::SetStreamSource(device,0,model.buffers[part.vertexBuffer].value,0,mesh->format.stride)>=0 &&
                       graphics::SubmitIndexed(device,gpu::Primitive::Triangles,0,part.indexOffset,part.indexCount,mesh->minimum,mesh->vertices)>=0;
                    if(ok)++draws;
                }
                ok=graphics::EndMaterialPass(shadowMaterial)>=0&&ok;
            }
            ok=graphics::EndMaterial(shadowMaterial)>=0&&ok;
            if(!ok)return Fail(error,"cannot submit driving shadow scenery");
        }
        SceneryShadowDraws detailDraws;
        if(!RenderDetailedSceneryShadows(device,light.viewProjection,detailDraws,error))return false;
        draws+=detailDraws.total;
        if(detailDraws.alpha&&!(shadowAlphaReportedProfiles&(1u<<profile))) {
            LogInfo("Driving scenery alpha shadows: profile=%u draws=%u firstDiffuse=%08x firstShader=%u depthMaterial=%s",
                profile,detailDraws.alpha,detailDraws.firstTexture,detailDraws.firstShader,
                detailDraws.firstShader==6?"treedepth":"worlddepth");
            shadowAlphaReportedProfiles|=1u<<profile;
        }
        Matrix drivingLightProjection;
        graphics::MatrixMultiply(drivingLightProjection.data(),simulationToScenery.data(),light.viewProjection);
        for(const auto* caster:local){
            const bool okay=caster->helicopter?caster->helicopter->RenderDepth(window,*caster->aircraftPose,drivingLightProjection,error,*caster->aircraftPivot):
                caster->renderer->RenderDepth(window,caster->vehicle->State(),drivingLightProjection,error,caster->vehicle->ZoneDamage());
            if(!okay)return false;
        }
        if(!shadowReported&&draws){LogInfo("Driving shadow map: %ux%u, %u scenery mesh draws and %u vehicles",shadowWidth,shadowHeight,draws,unsigned(local.size()));shadowReported=true;}
        return true;
    }
    bool SnapshotEnvironment(void* device,std::string& error){
        // Same pre-update copy as CubeMapTargets::PrepareSamplingSnapshot.
        // Sampling the active render cube would create attachment feedback.
        if(!environmentSnapshot.value){
            graphics::ImageInfo info{};
            if(graphics::GetTextureInfo(environmentTexture.value,0,&info)<0||
               graphics::CreateImage(device,{info.size,info.format,1,6,1,true},&environmentSnapshot.value)<0)
                return Fail(error,"cannot create aircraft environment snapshot");
        }
        for(unsigned face=0;face<6;++face){
            Object target;
            if(graphics::GetCubeSurface(environmentSnapshot.value,face,0,&target.value)<0||
               graphics::CopySurface(device,environmentFaces[face].value,target.value)<0)
                return Fail(error,"cannot copy aircraft environment snapshot");
        }
        return true;
    }
    bool CreateEnvironment(void* device,std::string& error){
        // CubeMapTargets::Create6BD4B0, PC high car reflection setting.
        constexpr unsigned edge=256;
        if(graphics::CreateImage(device,{{edge,edge},gpu::Format::BGRA8,1,6,1,true},&environmentTexture.value)<0)
            return Fail(error,"cannot create race environment cube");
        for(unsigned face=0;face<6;++face)
            if(graphics::GetCubeSurface(environmentTexture.value,face,0,&environmentFaces[face].value)<0 ||
               graphics::CreateSurface(device,{{edge,edge},gpu::Format::Depth16,1,1,1,true},&environmentDepth[face].value)<0)
                return Fail(error,"cannot create race environment face "+std::to_string(face));
        return true;
    }
    std::filesystem::path root;
    // Immutable layouts are shared by all meshes using the same vertex format.
    std::map<std::pair<unsigned,bool>,Object> meshDeclarations;
    std::unordered_map<unsigned,std::unique_ptr<Model>> models;
    std::vector<NativeTrackInstance> instances;
    std::vector<std::size_t> physicsInstances;
    struct VisibleInstance { const NativeTrackInstance* instance; Model* model; bool sky; };
    std::vector<VisibleInstance> visible;
    std::vector<std::array<float,3>> collisionPositions;
    std::vector<NativeSceneryGroupRequest> sceneryGroups;
    bool sceneryDirty=false;
    bool xboxWorldReported=false;
    float streamed[3]{};
    bool LoadSharedBindings(std::string& error) {
        std::ifstream manifest(platform::BundledAssetPath("manifests/garage-scene.txt"));
        if(!manifest)return Fail(error,"cannot open shared world shader bindings");
        std::string line;
        while(std::getline(manifest,line)) {
            std::istringstream row(line);std::string kind,name;row>>kind;
            if(kind!="window-reflection"&&kind!="window-reflection-fallback")continue;
            if(!(row>>name))return Fail(error,"invalid world window-reflection binding");
            unsigned key=~0u;for(unsigned char c:name)key=key*33u+c;
            (kind=="window-reflection"?windowReflectionKey:windowReflectionFallbackKey)=key;
        }
        return (windowReflectionKey&&windowReflectionFallbackKey)||Fail(error,"incomplete world window-reflection bindings");
    }
    void* WindowReflection() {
        if(auto* image=archive.Textures().Image(windowReflectionKey))return image;
        if(sharedTextures)if(auto* image=sharedTextures->Image(windowReflectionKey))return image;
        if(auto* image=archive.Textures().Image(windowReflectionFallbackKey))return image;
        return sharedTextures?sharedTextures->Image(windowReflectionFallbackKey):nullptr;
    }
    bool ApplySceneryGroups(std::string& error){
        return archive.SetSceneryGroups(sceneryGroups,error)&&
               collision.SetActiveSceneryGroups(archive.SceneryGroupNumbers(sceneryGroups),error);
    }
    bool SyncCollision(std::string& error){
        auto identifiers=archive.LoadedSectionIdentifiers();
        // SubmitRegionIdentifiers72DD70 uses the authored current-zone list,
        // not every resource retained by the native 650m render preload.
        // Keep the latter and the AI safety packs available for handover,
        // but do not let either make PVehicle680840's ground gate resident.
        const auto primary=collisionPositions.empty()?std::array<float,3>{streamed[0],streamed[1],streamed[2]}:
            SceneryPoint(collisionPositions.front().data());
        auto playerSections=archive.VisibleSections(primary.data());
        collision.SetDetailedSections(playerSections);
        if(!worldEffectSections || playerSections!=*worldEffectSections) {
            worldEffectSections=std::move(playerSections);
            residentWorldEffects.clear();
            // 72DD70/728060: retain world effects only for the player's
            // submitted sections and the three always-loaded resources.
            for(const auto& item:archive.WorldEffects()) {
                if(!item.section || item.section==2400 || item.section==2500 || item.section==2600 ||
                   std::find(worldEffectSections->begin(),worldEffectSections->end(),item.section)!=worldEffectSections->end())
                    residentWorldEffects.push_back(item);
            }
        }
        for(const auto& position:collisionPositions){
            const auto scenery=SceneryPoint(position.data());
            const auto nearby=archive.SectionIdentifiersNear(scenery.data(),100);
            identifiers.insert(identifiers.end(),nearby.begin(),nearby.end());
        }
        return collision.SetResidentSections(archive,identifiers,error);
    }
    bool RefreshFiltering(void* device,std::string& error){
        const unsigned level=platform::ReadNativeTextureFilteringLevel();
        if(!textureFilteringReady||textureFilteringLevel!=level){
            graphics::DeviceFeatures features;graphics::AdapterInfo adapter;
            if(graphics::DeviceCapabilities(device,&features)<0||graphics::QueryAdapter(nullptr,0,&adapter)<0)
                return Fail(error,"cannot query track texture filtering capabilities");
            textureFiltering=platform::NativeTextureFiltering(level,features,adapter.vendorId);
            textureUnits=std::min(features.textureUnits,16u);
            textureFilteringReady=true;textureFilteringLevel=level;
            for(auto& [key,model]:models)for(auto& mesh:model->meshes) {
                for(auto* material:{mesh->material,mesh->xboxRoad}) {
                    if(!material)continue;
                    IntParameter(material,"BaseMinTextureFilter",unsigned(textureFiltering.minFilter));
                    IntParameter(material,"BaseMagTextureFilter",unsigned(textureFiltering.magFilter));
                    IntParameter(material,"BaseMipTextureFilter",unsigned(textureFiltering.mipFilter));
                    IntParameter(material,"BaseTextureFilterParam",textureFiltering.anisotropy);
                }
                if(mesh->xboxRoad)FloatParameter(mesh->xboxRoad,"MipMapBias",platform::NativeXboxMipMapBias(level));
            }
        }
        return true;
    }
    bool Prepare(void* device,std::string& error,const std::function<bool()>& loadingFrame = {}){
        const bool prepareXbox=ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360;
        if(prepareXbox&&!modelsPreparedForXbox)models.clear();
        // A missing mapped resource can become resident with a later region.
        // Rebuild private candidates instead of substituting their PC records.
        std::erase_if(models,[](const auto& entry){
            return std::any_of(entry.second->meshes.begin(),entry.second->meshes.end(),
                [](const auto& mesh){return mesh->xboxResourcesPending;});
        });
        if(ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360 && !geometryOverlayReady){
            const auto path=platform::BundledAssetPath("profiles/xbox360/geometry.delta");
            if(!xbox360::PrepareGeometryOverlay(path.string().c_str()))return Fail(error,"invalid native Xbox geometry delta");
            geometryOverlayReady=true;models.clear();
        }
        if(!RefreshFiltering(device,error)||!PrepareWorldReflect(device,error))return false;
        const unsigned worldLod=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::WorldLod);
        if(!archive.Textures().Upload(device,error,worldLod<2?2-worldLod:0,loadingFrame))return false;
        instances.clear();
        physicsInstances.clear();
        for(auto instance:archive.Instances()){
            archive.ApplySceneryGroups(instance);
            sceneryPhysics.Apply(instance);
            if((MainViewDescriptor(instance.flags,true)||EnvironmentViewDescriptor(instance.flags,true))&&std::none_of(instance.models.begin(),instance.models.end(),[&](unsigned key){return environment.IsEnvironmentModel(key);})){
                if(instance.physicsPlacement!=~0u)physicsInstances.push_back(instances.size());
                instances.push_back(instance);
            }
        }
        // LoadTrackModel 6D1CF0 owns SceneModel::Sky independently of scenery.
        for(auto instance:sceneryPhysics.RoadblockProps()) {
            physicsInstances.push_back(instances.size());instances.push_back(instance);
        }
        if(!archive.Find(environment.SkyModel()))return Fail(error,"missing authored race sky model");
        NativeTrackInstance sky{};sky.models[0]=environment.SkyModel();sky.transform=identity;instances.push_back(sky);
        // Normal player view consumes the near and distant slots (28 and 30).
        // Scenery section loading allows either to borrow slot 2C.
        std::vector<const SolidModel*> additions;
        std::unordered_set<unsigned> selectedKeys;
        for(const auto& instance:instances)for(unsigned slot:{0u,2u,3u}){
            const SolidModel* source=archive.Find(instance.models[slot]);
            if(!source)source=archive.Find(instance.models[1]);
            if(source&&!models.contains(source->key)&&selectedKeys.insert(source->key).second)additions.push_back(source);
        }
        if(safehouseModel&&!models.contains(safehouseModel->key)&&selectedKeys.insert(safehouseModel->key).second)
            additions.push_back(safehouseModel);
        std::vector<unsigned> keys,demanded;
        if(prepareXbox)for(const auto* source:additions){
            if(!SelectNativeProfileTextureKeys(*source,GraphicsProfile::Xbox360,keys,error))return false;
            demanded.insert(demanded.end(),keys.begin(),keys.end());
        }
        std::sort(demanded.begin(),demanded.end());demanded.erase(std::unique(demanded.begin(),demanded.end()),demanded.end());
        // One private TPK read/upload batch for this selected sector, after
        // delta name resolution and before any model's GPU bindings exist.
        if(prepareXbox && (!profileTextures.Prepare(demanded,archive.Textures(),error) ||
            !profileTextures.Upload(device,demanded,archive.Textures(),error)))return false;
        for(const auto* source:additions){
            auto model=std::make_unique<Model>();model->source=source;
            model->profileTexturesPrepared=prepareXbox;
            for(unsigned key:source->textureKeys)model->textureImages.push_back(archive.Textures().Image(key));
            model->buffers.resize(source->vertexBuffers.size());
            for(unsigned i=0;i<source->vertexBuffers.size();++i)
                if(!UploadBuffer(device,source->vertexBuffers[i].data(),source->vertexBuffers[i].size(),model->buffers[i]))return Fail(error,"cannot upload track vertices: "+source->name);
            // LoadIndices 6E3EE0 accepts zero indices with a null GPU buffer.
            if(!source->indices.empty()&&!UploadBuffer(device,source->indices.data(),source->indices.size()*2,model->indices))return Fail(error,"cannot upload track indices: "+source->name);
            for(unsigned elementIndex=0;elementIndex<source->meshes.size();++elementIndex){
                const auto& element=source->meshes[elementIndex];
                if(!element.indexCount)continue;
                auto mesh=std::make_unique<Mesh>();mesh->source=&element;mesh->format=MeshFormat(element.shaderIndex);mesh->sky=element.shaderIndex==19||element.shaderIndex==21;
                if(!mesh->format.material)return Fail(error,"unsupported track shader "+std::to_string(element.shaderIndex)+" in "+source->name);
                const auto& bytes=source->vertexBuffers[element.vertexBuffer];
                if(bytes.size()%mesh->format.stride)return Fail(error,"invalid track vertex stride: "+source->name);
                const auto range=std::minmax_element(source->indices.begin()+element.indexOffset,source->indices.begin()+element.indexOffset+element.indexCount);
                mesh->minimum=*range.first;mesh->vertices=*range.second-*range.first+1;
                if(*range.second>=bytes.size()/mesh->format.stride)return Fail(error,"track index exceeds vertex stream: "+source->name);
                auto& declaration=meshDeclarations[{mesh->format.stride,mesh->format.normalMap}];
                if(!declaration.value)declaration=Declaration(device,mesh->format);
                mesh->declaration=declaration.value;
                if(!mesh->declaration||graphics::CreateNativeSceneMaterial(device,GraphicsProfile::PC,mesh->format.material,&mesh->material)<0)return Fail(error,"cannot create track material: "+source->name);
                int ordinaryQuality=-1,shadowQuality=-1;
                for(unsigned i=0;i<graphics::TechniqueCount(mesh->material);++i){
                    auto* technique=graphics::TechniqueAt(mesh->material,i);
                    if(graphics::ValidateMaterialTechnique(mesh->material,technique)!=0)continue;
                    const int quality=graphics::TechniqueQuality(technique),shadow=graphics::TechniqueShadowQuality(technique);
                    if(shadow==0&&quality>ordinaryQuality){mesh->ordinaryTechnique=technique;ordinaryQuality=quality;}
                    if(shadow==2&&quality>shadowQuality){mesh->shadowTechnique=technique;shadowQuality=quality;}
                }
                IntParameter(mesh->material,"ColorWriteMode",15);IntParameter(mesh->material,"FEColorWriteFlag",15);
                // (-Y,Z,X) has determinant -1, so authored CCW becomes CW.
                IntParameter(mesh->material,"Cull_Mode",unsigned(mesh->sky?gpu::CullMode::None:gpu::CullMode::Clockwise));
                IntParameter(mesh->material,"BaseMinTextureFilter",unsigned(textureFiltering.minFilter));
                IntParameter(mesh->material,"BaseMagTextureFilter",unsigned(textureFiltering.magFilter));
                IntParameter(mesh->material,"BaseMipTextureFilter",unsigned(textureFiltering.mipFilter));
                IntParameter(mesh->material,"BaseTextureFilterParam",textureFiltering.anisotropy);
                for(unsigned slot=0;slot<element.textureSlots.size();++slot){
                    const unsigned index=element.textureSlots[slot];if(index>=source->textureKeys.size())continue;
                    static constexpr const char* parameters[]{"diffusemap","normalmap","heightmap","specularmap","opacitymap"};
                    TextureParameter(mesh->material,parameters[slot],archive.Textures().Image(source->textureKeys[index]));
                    if(slot==0)if(const auto* texture=archive.Textures().Find(source->textureKeys[index])) {
                        mesh->transparent=frontend::native::PublishNativeGaragePlatformSurface(mesh->material,*texture);
                        mesh->sorted=texture->sortMode==2 || texture->sortPriority!=0;
                        mesh->doubleSided=WorldSurfaceDoubleSided(*texture);
                        mesh->uvAnimation=texture->uvAnimation;
                    }
                }
                MatrixParameter(mesh->material,"TextureOffsetMatrix",identity.data());
                const float white[]{1,1,1,1},black[]{0,0,0,0},light[]{0,0,1,0},noFog[]{0,1,0,0};
                VectorParameter(mesh->material,"TextureOffset",black);
                VectorParameter(mesh->material,"AmbientColour",white);VectorParameter(mesh->material,"DiffuseColour",black);
                VectorParameter(mesh->material,"LocalLightVec",light);VectorParameter(mesh->material,"ShadowColour",white);
                VectorParameter(mesh->material,"Fog_Const_3",noFog);FloatParameter(mesh->material,"Brightness",1);
                IntParameter(mesh->material,"DoFog",0);IntParameter(mesh->material,"ShadowMapEnabled",0);
                // Retain the authored world/normal streams as well as roads;
                // selecting only reflection leaves ordinary pavement on PC.
                if(prepareXbox && !SelectNativeProfileGeometry(*source,elementIndex,
                        GraphicsProfile::Xbox360,mesh->xboxGeometry,error))return false;
                const bool changed=prepareXbox && mesh->xboxGeometry.shaderChanged;
                bool namesChanged=false;
                if(prepareXbox)for(unsigned slot=0;slot<5;++slot){
                    const unsigned index=element.textureSlots[slot];
                    if(index<source->textureKeys.size()&&mesh->xboxGeometry.textureKeys[slot]!=source->textureKeys[index])namesChanged=true;
                }
                // Entering Xbox rebuilds the resident set before drawing. PC meshes
                // have no consumers for the exclusive Xbox material or its shaders.
                if(prepareXbox && (element.shaderIndex==0||element.shaderIndex==1||element.shaderIndex==3||
                    element.shaderIndex==5||element.shaderIndex==6||element.shaderIndex==19||changed||namesChanged)){
                    const auto xboxFormat=changed?MeshFormat(mesh->xboxGeometry.shader):mesh->format;
                    // This delta changes world0 -> tree6. Both own the exact
                    // position/normal/colour/UV stream36; no vertex conversion.
                    if(xboxFormat.stride!=mesh->format.stride)return Fail(error,"Xbox geometry stream layout differs: "+source->name);
                    if(graphics::CreateNativeSceneMaterial(device,GraphicsProfile::Xbox360,xboxFormat.material,&mesh->xboxRoad)<0 ||
                       graphics::CopyCompatibleMaterialParameters(mesh->material,mesh->xboxRoad)<0)
                        return Fail(error,"cannot prepare Xbox world material for "+source->name);
                    FloatParameter(mesh->xboxRoad,"MipMapBias",platform::NativeXboxMipMapBias(textureFilteringLevel));
                    mesh->xboxTransparent=mesh->transparent;mesh->xboxSorted=mesh->sorted;
                    mesh->xboxDoubleSided=mesh->doubleSided;
                    mesh->xboxUvAnimation=mesh->uvAnimation;
                    if(geometryOverlayReady){
                        const unsigned sourceSlot=element.textureSlots[0];
                        const auto* authored=sourceSlot<source->textureKeys.size()?archive.Textures().Find(source->textureKeys[sourceSlot]):nullptr;
                        for(unsigned slot=0;slot<5;++slot){
                            const auto key=mesh->xboxGeometry.textureKeys[slot];if(!key)continue;
                            static constexpr const char* names[]{"diffusemap","normalmap","heightmap","specularmap","opacitymap"};
                            // Names also clears auxiliary slots which trees.fx
                            // never samples. Do not demand their GPU images.
                            if(!graphics::FindMaterialParameter(mesh->xboxRoad,names[slot]))continue;
                            const auto baselineSlot=element.textureSlots[slot];
                            const unsigned baseline=baselineSlot<source->textureKeys.size()?source->textureKeys[baselineSlot]:0;
                            // requested is the delta/table identity; record is
                            // the original, potentially different source key.
                            auto* image=model->profileTexturesPrepared?
                                profileTextures.Image(key,baseline,archive.Textures()):archive.Textures().Image(baseline);
                            if(model->profileTexturesPrepared&&profileTextures.Mapped(key)&&!image){
                                mesh->xboxResourcesPending=true;continue;
                            }
                            TextureParameter(mesh->xboxRoad,names[slot],image);
                            if(slot==1 && mesh->xboxGeometry.shader==3) {
                                // 10031864 reads the bound normal TextureInfo+24.
                                const auto* record=archive.Textures().Find(baseline);
                                if(model->profileTexturesPrepared)record=profileTextures.Resolve(key,record,archive.Textures());
                                if(record)IntParameter(mesh->xboxRoad,"IsParallexMapped",environment.UsesParallax(record->key));
                            }
                            if(slot==0){
                                const auto* record=archive.Textures().Find(baseline);
                                const auto* texture=model->profileTexturesPrepared?
                                    profileTextures.Resolve(key,record,archive.Textures()):record;
                                // Preserve the existing native handling when
                                // an unchanged authored diffuse is not resident.
                                if(!texture)continue;
                                const auto surface=NativeProfileTextureSurface(*texture,key,authored?authored->effectKey:0,true);
                                mesh->xboxTransparent=frontend::native::PublishNativeGaragePlatformSurface(mesh->xboxRoad,surface);
                                mesh->xboxSorted=surface.sortMode==2 || surface.sortPriority!=0;
                                // ResolveTextureMetadataCopy consumes this
                                // resolved surface, without OR-ing baseline flags.
                                mesh->xboxDoubleSided=WorldSurfaceDoubleSided(surface);
                                mesh->xboxUvAnimation=surface.uvAnimation;
                            }
                        }
                    }
                }
                // The private Xbox material validates only while that profile
                // is active. Switching to Xbox rebuilds these model owners.
                for(unsigned profile=0;profile<(prepareXbox?2u:1u);++profile) {
                    const unsigned shader=profile&&geometryOverlayReady?mesh->xboxGeometry.shader:element.shaderIndex;
                    auto* material=profile?mesh->xboxRoad:mesh->material;
                    if(!material || shader!=1)continue;
                    auto& choices=mesh->worldReflectChoices[profile];
                    choices.resize(worldReflectDescriptors.size(),nullptr);
                    for(int index:worldReflectTechniques.indices)if(index>=0 && !choices[index]) {
                        auto* t=NativeWorldReflectTechnique(material,worldReflectDescriptors,index,profile!=0);
                        if(!t || graphics::ValidateMaterialTechnique(material,t)!=0)
                            return Fail(error,"missing supported worldreflect profile technique: "+source->name);
                        choices[index]=t;
                    }
                }
                model->stageMask|=(1u<<mesh->Stage())|(1u<<mesh->Stage(true));
                model->meshes.push_back(std::move(mesh));
            }
            // ShadowMeshBuilder::Measure accepts a whole model only when
            // each part belongs to a shadow stream with an eligible texture.
            // Xbox geometry/texture deltas can introduce a cutout independently
            // of the PC record. Never merge its quads into an opaque depth draw.
            for(unsigned profile=0;profile<2;++profile)
                model->shadowCaster[profile]=CanMergeShadow(*model,profile!=0);
            models.emplace(source->key,std::move(model));
            if(loadingFrame&&!loadingFrame())return false;
        }
        modelsPreparedForXbox=prepareXbox;
        return true;
    }
};
NativeRaceWorld::NativeRaceWorld()=default;
NativeRaceWorld::~NativeRaceWorld()=default;
bool NativeRaceWorld::TakeFirstViewAfterLoad(){return std::exchange(state_->firstViewAfterLoad,false);}
bool NativeRaceWorld::Loaded()const{return bool(state_);}
const float* NativeRaceWorld::SunDirection() const {return state_->environment.SunDirection();}
unsigned NativeRaceWorld::NeighbourhoodName(const float position[3]) const {
    return state_?state_->archive.NeighbourhoodName(position):0;
}
void* NativeRaceWorld::EnvironmentTexture() const {return state_?state_->environmentTexture.value:nullptr;}
void NativeRaceWorld::SetSharedTextures(const TextureArchive& textures) {if(state_)state_->sharedTextures=&textures;}
car::NativeVehicleLighting NativeRaceWorld::VehicleLighting(const TextureArchive* sharedTextures) const {
    car::NativeVehicleLighting lighting;
    if(state_) {
        lighting.rig=GetLightRigPreset(LightRigPresetId::World).rig;
        lighting.sunDirection=state_->environment.SunDirection();
        lighting.environment=state_->environmentTexture.value;
        lighting.sky=&state_->environment;
        lighting.sharedTextures=sharedTextures;
        lighting.shadowMap=state_->shadowDepth.value;
        lighting.shadowColourMap=state_->shadowColour.value;
        lighting.shadowProjection=&state_->drivingShadowProjection;
        lighting.shadowWidth=state_->shadowWidth;
        lighting.shadowHeight=state_->shadowHeight;
    }
    return lighting;
}
const NativeTrackArchive* NativeRaceWorld::Archive()const{return state_?&state_->archive:nullptr;}
world::NativeTrackCollision* NativeRaceWorld::Collision(){return state_?&state_->collision:nullptr;}
const world::WorldQueryScene* NativeRaceWorld::Scene()const{return state_?&state_->collision.Scene():nullptr;}
void NativeRaceWorld::Release(){state_.reset();}
bool NativeRaceWorld::UpdateCollisionPositions(std::span<const std::array<float,3>> positions,std::string& error){
    if(!state_)return Fail(error,"native track world is not loaded");
    for(const auto& p:positions)for(float value:p)if(!std::isfinite(value))return Fail(error,"non-finite racer collision position");
    state_->collisionPositions.assign(positions.begin(),positions.end());
    return state_->SyncCollision(error);
}
bool NativeRaceWorld::RestoreRaceScenery(platform::frontend::Window& window,std::string& error) {
    if(!state_)return Fail(error,"native track world is not loaded");
    if(!state_->sceneryPhysics.Restore(state_->archive,error,state_->placementMask))return false;
    state_->namedEffects.clear();
    state_->skids.StopAll();state_->skidHistory.clear();
    state_->worldEmitters.RemoveEffects(0xf7000000u); // CleanParticlesOnRaceRestart509B20.
    // Prepare rebuilds instance copies from the authored archive while keeping
    // the existing models, textures and render targets.
    return state_->SyncCollision(error)&&state_->Prepare(window.Device(),error);
}
void NativeRaceWorld::UpdateSkidMarks(std::span<car::NativeDrivingVehicle* const> cars) {
    if(!state_)return;auto& state=*state_;
    std::vector<std::uintptr_t> observed;observed.reserve(cars.size());
    for(unsigned carIndex=0;carIndex<cars.size();++carIndex) {
        const auto& vehicle=*cars[carIndex];const auto& body=vehicle.State();
        const auto identity=vehicle.CollisionIdentity();observed.push_back(identity);
        auto& history=state.skidHistory[identity];
        // EffectsAllowed746750: the main player is special; other cars use
        // the preceding drawn frame750E30 and its nearest view1/2/3 distance.
        const bool settled=carIndex==0 || (history.drawn && !(history.nearest>80.f));
        history.drawn=false;history.nearest=1000000.f;
        for(unsigned wheel=0;wheel<4;++wheel) {
            const auto maker=identity+wheel+1;
            const auto sample=vehicle.SkidWheel(wheel);const auto& pose=body.brakes[wheel];
            const auto position=SceneryPoint(pose.data()+12);
            std::array<float,3> movement{};
            for(unsigned axis=0;axis<3;++axis)movement[axis]=position[axis]-history.position[wheel][axis];
            history.position[wheel]=position;
            if(!settled || !sample.grounded || !(sample.width>0)) {state.skids.Stop(maker);continue;}
            state.skids.ObserveWheel(maker,{pose,movement,sample.grounded,sample.lateral,sample.forward,sample.width},
                state.collision.Scene(),unsigned(sim::worldClockState.publishedTicks));
        }
    }
    std::erase_if(state.skidHistory,[&](const auto& entry) {
        if(std::find(observed.begin(),observed.end(),entry.first)!=observed.end())return false;
        for(unsigned wheel=0;wheel<4;++wheel)state.skids.Stop(entry.first+wheel+1);return true;
    });
}
void NativeRaceWorld::ObserveSkidRender(const car::NativeDrivingVehicle& vehicle,const float eye[3]) {
    if(!state_)return;
    auto& history=state_->skidHistory[vehicle.CollisionIdentity()];
    // CarRenderConn750E30 publishes drawnStamp only for views1/2/3.
    // Both calls below follow successful actual vehicle submissions.
    const volatile float distance=math::Distance3(eye,vehicle.State().body.data()+12);
    history.nearest=std::min(history.nearest,float(distance));history.drawn=true;
}
bool NativeRaceWorld::StepSceneryPhysics(float dt,std::span<car::NativeDrivingVehicle* const> cars,std::string& error) {
    if(!state_)return Fail(error,"native track world is not loaded");
    if(!state_->sceneryPhysics.Step(dt,cars,state_->collision,error))return false;
    if(!state_->UpdateSceneryEffects(error))return false;
    for(const auto index:state_->physicsInstances)state_->sceneryPhysics.Apply(state_->instances[index]);
    return true;
}
bool NativeRaceWorld::SpawnRoadblockProp(platform::frontend::Window& window,unsigned identity,
        const std::string& resource,unsigned collectionKey,const std::array<float,16>& pose,
        bool spikes,std::string& error) {
    return state_&&state_->sceneryPhysics.SpawnRoadblockProp(state_->archive,identity,resource,collectionKey,pose,spikes,error)&&state_->Prepare(window.Device(),error);
}
void NativeRaceWorld::RemoveRoadblockProps(std::span<const unsigned> identities) {
    if(!state_)return;
    state_->sceneryPhysics.RemoveRoadblockProps(identities);
    for(const auto index:state_->physicsInstances) {
        auto& instance=state_->instances[index];
        if(std::find(identities.begin(),identities.end(),instance.physicsPlacement)!=identities.end())instance.physicsVisible=false;
    }
}
world::NativeSceneryBodyCounts NativeRaceWorld::SceneryBodyCounts() const {
    return state_?state_->sceneryPhysics.BodyCounts():world::NativeSceneryBodyCounts{};
}
std::span<const unsigned> NativeRaceWorld::SpikeHits()const{return state_?state_->sceneryPhysics.SpikeHits():std::span<const unsigned>{};}
std::span<const world::NativeSceneryContact> NativeRaceWorld::SceneryContacts() const {
    return state_?state_->sceneryPhysics.Contacts():std::span<const world::NativeSceneryContact>{};
}
std::span<const world::NativeSceneryBreakerZone> NativeRaceWorld::SceneryBreakerZones() const {
    return state_?state_->sceneryPhysics.BreakerZones():std::span<const world::NativeSceneryBreakerZone>{};
}
std::span<const world::NativeSceneryMomentStream> NativeRaceWorld::SceneryMomentStreams() const {
    return state_?state_->sceneryPhysics.MomentStreams():std::span<const world::NativeSceneryMomentStream>{};
}
std::span<const world::NativeSceneryRaceNis> NativeRaceWorld::SceneryRaceNisEvents() const {
    return state_?state_->sceneryPhysics.RaceNisEvents():std::span<const world::NativeSceneryRaceNis>{};
}
float NativeRaceWorld::LastGameplayMoment() const {
    return state_?state_->sceneryPhysics.LastGameplayMoment():0.f;
}
bool NativeRaceWorld::DisableSceneryGroup(std::string_view name,std::string& error){
    if(!state_){error="scenery group requires the resident world";return false;}
    auto requests=state_->sceneryGroups;
    auto found=std::find_if(requests.begin(),requests.end(),[&](const auto& r){return r.name==name;});
    if(found==requests.end())requests.push_back({std::string(name),false,false});
    else found->enabled=false;
    // ENISWorldGeometry -> SceneryGroupRegistry::Disable72C620 clears
    // the collision activation byte and sets rendering's hidden bit0x10.
    return SetSceneryGroups(requests,error);
}
bool NativeRaceWorld::LeaveRace(std::span<const NativeSceneryGroupRequest> binBarriers,std::string& error){
    if(!state_)return Fail(error,"native track world is not loaded");
    // basicrace.done: DisableBarriers5DBF00, EnableBinBarriers5E3020.
    // Remove only the race placement gate; retain the live scenery physics.
    state_->placementMask&=~4u;
    if(!state_->sceneryPhysics.Sync(state_->archive,error,state_->placementMask))return false;
    return SetSceneryGroups(binBarriers,error);
}
bool NativeRaceWorld::SetSceneryGroups(std::span<const NativeSceneryGroupRequest> requests,std::string& error){
    if(!state_)return Fail(error,"native track world is not loaded");
    state_->sceneryGroups.assign(requests.begin(),requests.end());
    state_->sceneryDirty=true;
    return state_->ApplySceneryGroups(error)&&state_->SyncCollision(error);
}
bool NativeRaceWorld::Load(platform::frontend::Window& window,const std::filesystem::path& root,const float position[3],std::string& error,
                           const std::function<bool()>& loadingFrame,bool raceActive){
    auto next=std::make_unique<State>();
    next->root=root;
    if(!next->LoadSkids(error))return false;
    next->placementMask=(platform::ReadNativeVideoDetail(platform::NativeVideoDetail::WorldLod)<3?0x80000u:0x40000u) |
                        (raceActive?4u:0u);
    if(!next->fxAttributes.image.Load(root/"GLOBAL/attributes.bin","db",error))return false;
    const auto sceneryPosition=SceneryPoint(position);
    const auto present=[&]{return !loadingFrame||loadingFrame();};
    if(!next->sceneryPhysics.Load(root,error)||!next->LoadSharedBindings(error)||!present()||
       !next->archive.Load(root,sceneryPosition.data(),error,loadingFrame)||!present()||
       !next->collision.Load(root,next->archive,error)||!next->sceneryPhysics.Sync(next->archive,error,next->placementMask)||!present()||
       !next->environment.Load(root,error,next->archive.WeatherParameters())||
       !next->CreateEnvironment(window.Device(),error)||!next->CreateShadows(window,error)||!present()||
       !next->Prepare(window.Device(),error,loadingFrame))return false;
    std::copy_n(sceneryPosition.data(),3,next->streamed);
    if(!next->ApplySceneryGroups(error)||!next->SyncCollision(error))return false;
    LogInfo("Native track loaded %u sections, %u placements, %u models and %u textures",next->archive.LoadedSections(),unsigned(next->archive.Instances().size()),unsigned(next->models.size()),unsigned(next->archive.Textures().Textures().size()));
    state_=std::move(next);return true;
}
bool NativeRaceWorld::InTunnelStrict()const{return state_&&state_->rain.InTunnelStrict();}
NativeSkyPhase NativeRaceWorld::SkyPhase() const {return state_?state_->environment.SkyPhase():NativeSkyPhase{};}
void NativeRaceWorld::SetSkyPhase(NativeSkyPhase value) {if(state_)state_->environment.SetSkyPhase(value);}
unsigned NativeRaceWorld::AmbienceBankAt(const float position[3])const {
    return state_?state_->environment.AmbienceBankAt(SceneryPoint(position).data()):0;
}
void NativeRaceWorld::SetRainChance(float chance) {if(state_)state_->environment.SetRainChance(chance);}
bool NativeRaceWorld::UpdateVehicleEmitters(std::span<const DrivingShadowCaster> cars,
        const float eye[3],bool cinematic,const float view[16],std::string& error){
    if(!state_)return Fail(error,"native track world is not loaded");
    std::vector<std::pair<std::uintptr_t,unsigned>> liveAnchors;
    const float direction[]{view[2],view[6],view[10]};
    const auto sourceEye=SceneryPoint(eye),sourceForward=SceneryPoint(direction);
    std::vector<car::NativeVehicleEmitterFrame> anchors;
    for(unsigned index=0;index<cars.size();++index){
        const auto& source=cars[index];if(!source.vehicle||!source.renderer)continue;
        const auto owner=reinterpret_cast<std::uintptr_t>(source.vehicle);
        const auto& pose=source.vehicle->State();
        if(!source.renderer->CollectNitrousEmitters(pose,anchors,error,source.vehicle->ZoneDamage()))return false;
        // 7561C0/CanUpdateSteering: primary/ICE owners bypass distance;
        // the native ride list contains the loaded models submitted this frame.
        const bool admitted=pose.nitrousActive&&(index==0||cinematic||[&]{
            // Match GetRenderMatrix738B40's physical model-pivot rebase.
            float origin[]{pose.body[12],pose.body[13],pose.body[14]};
            for(unsigned axis=0;axis<3;++axis)for(unsigned component=0;component<3;++component)
                origin[axis]-=pose.modelPivot[component]*pose.body[component*4+axis];
            const float reach=math::StoreCalculation32(math::Calculation(VehicleEffectScale())*80.f);
            return !(math::geometry::Distance3DRaw(origin,eye,false)>reach);
        }());
        for(const auto& anchor:anchors){
            liveAnchors.emplace_back(owner,anchor.anchor);
            Matrix transform{};
            if(admitted&&anchor.key)graphics::MatrixMultiply(transform.data(),anchor.transform.data(),simulationToScenery.data());
            if(!state_->worldEmitters.SetVehicle(state_->fxAttributes.image,owner,anchor.anchor,
                anchor.key,transform.data(),SceneryPoint(pose.velocity.data()),admitted,
                sourceEye,sourceForward,error))return false;
        }
    }
    state_->worldEmitters.PruneVehicles(liveAnchors);return true;
}
void NativeRaceWorld::AdvanceEnvironment(float frameSeconds,float worldSeconds,bool weatherActive){
    state_->environment.Advance(frameSeconds,worldSeconds,weatherActive);
    state_->worldEmitters.Advance(worldSeconds); // RenderConn6E7A00 -> EmitterSystem50D320.
}
bool NativeRaceWorld::RenderEnvironment(platform::frontend::Window& window,const camera::CameraFrame& primary,const float focus[3],std::string& error){
    return RenderEnvironment(window,primary,focus,{},error);
}
bool NativeRaceWorld::RenderEnvironment(platform::frontend::Window& window,const camera::CameraFrame& primary,
        const float focus[3],std::span<const DrivingShadowCaster> cars,std::string& error,NativeSunFlare* sun,unsigned requestedCameraMode){
#if defined(__x86_64__)
    if(!state_)return Fail(error,"native track world is not loaded");
    auto& state=*state_;
    std::memcpy(&state.environmentPrimary,&primary,sizeof primary);
    // EnvironmentMapCamera6DA350 consumes the original Z-up eWorld camera;
    // the native driving view is Y-up. Convert at this boundary only.
    Matrix sceneryView;
    graphics::MatrixMultiply(sceneryView.data(),sceneryToSimulation.data(),&primary);
    const unsigned step=std::bit_cast<unsigned>(float(primary.step));
    unsigned zero=0,published=0;
    camera::FramePublicationEnvironment publication{zero,zero,zero,published,nullptr};
    camera::PublishCameraFrame(state.environmentPrimary,sceneryView.data(),step,publication);
    for(unsigned index=0;index<state.environmentViews.size();++index)state.environmentViews[index].index=index;
    state.environmentViews[1].camera=&state.environmentPrimary;
    std::array<void*,6> bindings{};
    for(unsigned face=0;face<6;++face)bindings[face]=&state.environmentIndices[face];
    EnvironmentMapCamera::BindViews(state.environmentViews,bindings);
    // EnvironmentMapCamera6DA350 uses the car-reflection level itself as
    // the update cadence. Preserve table8F9018's six/four/one-frame cycles.
    const unsigned pace=std::clamp(platform::ReadNativeVideoDetail(platform::NativeVideoDetail::CarReflection),1u,3u);
    const unsigned divisors[]{0x42000000u,6,4,1};
    const auto patterns=[] {
        std::array<unsigned,78> p{};
        for(unsigned face=0;face<6;++face)p[face*7]=1;
        constexpr unsigned medium[]{1,1,0,0,1,0,1,0,1,0,1,0,1,0,0,1,1,0,1,0,0,0,1,1};
        std::copy(std::begin(medium),std::end(medium),p.begin()+36);
        std::fill(p.begin()+72,p.end(),1u);return p;
    }();
    const unsigned nearWord=0x3f000000u,farWord=0x42c80000u;
    const unsigned short angle=0x4000;
    const float up[]{0,0,1},eyeOffset[]{0,0,0};float orientation[16];
    EnvironmentMapContext context{state.environmentViews[1],up,orientation,pace,state.environmentTick,
        divisors,patterns.data(),nearWord,farWord,angle,step,publication};
    auto sceneryFocus=SceneryPoint(focus);
    // PlayerFocus756060 subtracts this displacement; placement adds it back.
    sceneryFocus[2]-=.95f;
    PlaceEnvironmentMapCameras(sceneryFocus.data(),eyeOffset,context);
    Object display,depth;
    if(graphics::GetBackBuffer(window.Device(),&display.value)<0 ||
       graphics::GetDepthSurface(window.Device(),&depth.value)<0)return Fail(error,"cannot borrow race environment restoration view");
    const auto saved=graphics::GetPipelineState(window.Device());
    bool okay=true;
    // RenderPlanarReflection6DE300 precedes cube views. View4 borrows the
    // primary camera (6C06A0), with its own 320x240 target and PC projection.
    // It is a projected scene texture, not a reflected world-space camera.
    // 6DE300 keeps this producer for the prepared Xbox worldreflect owner:
    // its actual ReflectedTex binding still names the 6BCDC0 planar target.
    const auto roadProfile=ConfiguredGraphicsProfile();
    if(roadProfile==GraphicsProfile::PC || roadProfile==GraphicsProfile::Xbox360){
        okay=state.CreateRoadTargets(window.Device(),error);
        const unsigned quality=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::RoadReflection);
        if(okay && quality){
            auto& view=state.environmentViews[4];view.camera=&state.environmentPrimary;
            ViewProjectionPrefix projection{};
            ViewProjection::Configure(projection,view,{0,15000.f,false},
                {roadProfile==GraphicsProfile::Xbox360,int(window.Width()),int(window.Height()),
                 int(window.Width()),int(window.Height()),320,240});
            Matrix nativeView,nativeViewProjection;
            graphics::MatrixMultiply(nativeView.data(),simulationToScenery.data(),&projection.view);
            graphics::MatrixMultiply(nativeViewProjection.data(),simulationToScenery.data(),&projection.viewProjection);
            float sceneryEye[3];std::memcpy(sceneryEye,state.environmentPrimary.unknown00+0x40,12);
            const float nativeEye[]{-sceneryEye[1],sceneryEye[2],sceneryEye[0]};
            okay=graphics::SetRenderTarget(window.Device(),0,state.roadSurface.value)>=0 &&
                graphics::SetDepthSurface(window.Device(),state.roadDepth.value)>=0 &&
                graphics::SetViewport(window.Device(),{0,0,320,240,0,1})>=0 &&
                graphics::Clear(window.Device(),0,nullptr,3,0,1,0)>=0;
            if(!okay)error="cannot bind road reflection target";
            const bool scenery=quality>1 && state.environment.RoadWetness()>.01f;
            if(okay)okay=RenderView(window,nativeView.data(),nativeViewProjection.data(),nativeEye,view.projectionScale,false,error,scenery,true);
            // RenderPlanarReflection6DE43x notifies mirrored listeners only
            // on wet roads at detail2/3. HeliRenderConn7511E0 also rejects
            // view4 when RequestedCameraMode is 3 or higher.
            if(okay&&scenery&&requestedCameraMode<3)
                for(const auto&caster:cars)if(caster.helicopter&&caster.aircraftPose&&caster.aircraftPivot){
                    if(!caster.helicopter->Render(window,*caster.aircraftPose,nativeView.data(),nativeViewProjection.data(),nativeEye,error,*caster.aircraftPivot,true)){okay=false;break;}
                }
            if(okay && quality==3 && scenery)okay=state.FilterRoad(window.Device(),error);
            // Pooled flare publication follows the optional blur in 6DE300.
            void* const previousPlatform=view.platform;view.platform=&projection;
            if(okay && sun)okay=sun->RenderEnvironmentMarks(window,view,error);
            view.platform=previousPlatform;
            for(const auto& caster:cars){
                if(!okay)break;
                if(caster.renderer && caster.vehicle)
                    okay=caster.renderer->RenderEnvironmentFlares(window,*caster.vehicle,nativeView.data(),
                        nativeViewProjection.data(),nativeEye,4,view.projectionScale,caster.lightFlags,caster.blinkOffset,error);
            }
        }
    }
    // SceneRenderer::RenderEnvironmentViews (6DE300) walks scene views18..23. Cube sampling
    // face order is +X,-X,+Y,-Y,+Z,-Z, bound to19,21,22,23,18,20.
    const bool aircraftCube=ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360&&
        platform::ReadNativeVideoDetail(platform::NativeVideoDetail::CarReflection)&&
        std::any_of(cars.begin(),cars.end(),[](const auto&caster){return caster.helicopter!=nullptr;});
    if(okay&&aircraftCube)okay=state.SnapshotEnvironment(window.Device(),error);
    constexpr unsigned sceneToFace[]{4,0,5,1,2,3};
    for(unsigned face:sceneToFace) {
        if(!okay)break;
        if(!platform::ReadNativeVideoDetail(platform::NativeVideoDetail::CarReflection))break;
        auto* view=EnvironmentMapCamera::Instance().views[face];
        if(!view->enabled)continue;
        ViewProjectionPrefix projection{};
        // FrameRenderer::PrepareViews (6E7220) supplies the PC far override;
        // ASI1002DCE0/1002E2FD selects Xbox cube ranges from the view index.
        ViewProjection::Configure(projection,*view,{0,15000.f,false},
            {ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360,
             int(window.Width()),int(window.Height()),int(window.Width()),int(window.Height()),256,256});
        Matrix nativeView,nativeViewProjection;
        graphics::MatrixMultiply(nativeView.data(),simulationToScenery.data(),&projection.view);
        graphics::MatrixMultiply(nativeViewProjection.data(),simulationToScenery.data(),&projection.viewProjection);
        const auto* frame=static_cast<const camera::CameraFrame*>(view->camera);
        float sceneryEye[3];std::memcpy(sceneryEye,frame->unknown00+0x40,12);
        const float nativeEye[]{-sceneryEye[1],sceneryEye[2],sceneryEye[0]};
        okay=graphics::SetRenderTarget(window.Device(),0,state.environmentFaces[face].value)>=0 &&
            graphics::SetDepthSurface(window.Device(),state.environmentDepth[face].value)>=0 &&
            graphics::SetViewport(window.Device(),{0,0,256,256,0,1})>=0 &&
            graphics::Clear(window.Device(),0,nullptr,3,0,1,0)>=0;
        if(!okay){error="cannot select or clear race environment face "+std::to_string(face);break;}
        // SceneRenderer6DE300 always draws the sky. UpdateData controls the
        // scenery submission in the dynamic reflection independently.
        const bool update=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::CarReflectionUpdate)!=0;
        if(!RenderView(window,nativeView.data(),nativeViewProjection.data(),nativeEye,view->projectionScale,true,error,update)){okay=false;break;}
        // RenderEnvironmentViews6DE7CA notifies opaque vehicle listeners
        // only for the Xbox rear cube face20; PC cube views omit them.
        if(ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360&&view->index==20)for(const auto&caster:cars)if(caster.helicopter&&caster.aircraftPose&&caster.aircraftPivot){
            if(!caster.helicopter->Render(window,*caster.aircraftPose,nativeView.data(),nativeViewProjection.data(),nativeEye,error,*caster.aircraftPivot,false,state.environmentSnapshot.value)){okay=false;break;}
        }
        if(!okay)break;
        // RenderEnvironmentViews6DE300 publishes pooled flares after scenery.
        // Keep the original Z-up camera/projection for their world-space quads.
        void* const previousPlatform=view->platform;view->platform=&projection;
        const bool flaresOkay=!sun||sun->RenderEnvironmentMarks(window,*view,error);
        view->platform=previousPlatform;
        if(!flaresOkay){okay=false;break;}
        // 6DE7xx: VehicleFlareRenderer(view,0,1) follows pooled flares.
        for(const auto& caster:cars) {
            if(!caster.renderer || !caster.vehicle)continue;
            if(!caster.renderer->RenderEnvironmentFlares(window,*caster.vehicle,
                    nativeView.data(),nativeViewProjection.data(),nativeEye,view->index,
                    view->projectionScale,caster.lightFlags,caster.blinkOffset,error)) {
                okay=false;break;
            }
        }
        if(!okay)break;
    }
    if(okay && platform::ReadNativeVideoDetail(platform::NativeVideoDetail::ShadowDetail))
        okay=state.RenderSceneryShadow(window,primary,sceneryView,cars,error);
    const bool restored=graphics::SetRenderTarget(window.Device(),0,display.value)>=0 &&
        graphics::SetDepthSurface(window.Device(),depth.value)>=0 &&
        graphics::SetViewport(window.Device(),{0,0,window.Width(),window.Height(),0,1})>=0 &&
        graphics::SetPipelineState(window.Device(),saved)>=0;
    ++state.environmentTick;
    return (okay&&restored)||Fail(error,error.empty()?"cannot restore race view after environment rendering":error);
#else
    return Fail(error,"native race environment cameras require x86-64");
#endif
}
bool NativeRaceWorld::SetSafehouseMarkers(std::span<const race::native::NativeSafehouseZone> zones,
        bool visible,unsigned careerBin,std::string& error) {
    if(!state_)return Fail(error,"safehouse markers require a loaded world");
    auto& s=*state_;
    if(!visible||zones.empty()) {
        for(auto& marker:s.safehouseMarkers)marker.eligible=false;
        return true;
    }
    if(!s.safehouseModel&&!s.LoadSafehouseModel(error))return false;
    for(const auto& zone:zones) {
        auto it=std::find_if(s.safehouseMarkers.begin(),s.safehouseMarkers.end(),
            [&](const auto& marker){return marker.collection==zone.collectionKey;});
        if(it==s.safehouseMarkers.end()) {
            auto& marker=s.safehouseMarkers.emplace_back();
            marker.collection=zone.collectionKey;
            s.safehouseResidencyDirty=true;
            auto& instance=marker.instance;
            // ConfigureIcon601Dxx supplies heading zero for a safehouse.
            instance.transform=identity;
            instance.centre=SceneryPoint(zone.placement.position.data());
            std::copy_n(instance.centre.data(),3,instance.transform.data()+12);
            instance.section=s.archive.SectionAt(instance.centre.data());
            for(unsigned axis=0;axis<3;++axis) {
                instance.minimum[axis]=instance.centre[axis]+s.safehouseModel->minimum[axis];
                instance.maximum[axis]=instance.centre[axis]+s.safehouseModel->maximum[axis];
            }
            it=std::prev(s.safehouseMarkers.end());
        }
        it->eligible=zone.EnabledAtBin(careerBin);
    }
    return true;
}
bool NativeRaceWorld::PrepareView(platform::frontend::Window& window,const float eye[3],std::string& error){
    if(!state_)return Fail(error,"native track world is not loaded");
    auto& state=*state_;
    const bool prepareXbox=ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360;
    const auto sceneryPosition=SceneryPoint(eye);
    state.environment.SetWeatherPosition(sceneryPosition.data());
    const float dx=sceneryPosition[0]-state.streamed[0],dy=sceneryPosition[1]-state.streamed[1];
    if(dx*dx+dy*dy>100*100){
        // TrackStreamer 72BD60/72DAC0 keeps the sections shared by consecutive
        // working sets. Keep the previous owners alive while checking borrowers.
        NativeTrackArchive previous(std::move(state.archive));
        state.instances.clear();
        state.worldEffectSections.reset();
        state.safehouseResidencyDirty=true;
        state.residentWorldEffects.clear();
        if(!state.archive.LoadRegion(previous,sceneryPosition.data(),error))return false;
        std::erase_if(state.models,[&](const auto& entry) {
            const auto& model=*entry.second;
            const auto* source=model.source==state.safehouseModel?state.safehouseModel:state.archive.Find(entry.first);
            if(source!=model.source)return true;
            for(std::size_t i=0;i<source->textureKeys.size();++i) {
                const auto key=source->textureKeys[i];
                auto* image=state.archive.Textures().Image(key);
                if(image!=model.textureImages[i] || (!image && state.archive.Textures().Find(key)))return true;
            }
            return false;
        });
        if(!state.sceneryPhysics.Sync(state.archive,error,state.placementMask)||!state.ApplySceneryGroups(error)||!state.SyncCollision(error)||!state.Prepare(window.Device(),error))return false;
        state.sceneryDirty=false;
        std::copy_n(sceneryPosition.data(),3,state.streamed);
    }
    // A region load prepares the new models for the active profile in this frame.
    // Switching the view to PC keeps existing dual-profile materials resident.
    if(state.sceneryDirty || (prepareXbox && !state.modelsPreparedForXbox)){
        if(!state.Prepare(window.Device(),error))return false;
        state.sceneryDirty=false;
    }
    if(ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360&&!state.PrepareCubeMirror(window.Device(),error))return false;
    if(!state.UpdateSafehouseEmitters(error))return false;
    return state.rain.Prepare(window,state.archive.Textures(),state.sharedTextures,state.archive.TrackPathZones(),error);
}
bool NativeRaceWorld::Render(platform::frontend::Window& window,const float view[16],const float viewProjection[16],const float eye[3],float projectionScale,std::string& error){
    if(!state_)return Fail(error,"native track world is not loaded");
    const float forward[]{view[2],view[6],view[10]};
    if(!state_->worldEmitters.UpdateWorld(state_->fxAttributes.image,state_->residentWorldEffects,
            SceneryPoint(eye),SceneryPoint(forward),error))return false;
    return RenderView(window,view,viewProjection,eye,projectionScale,false,error);
}
bool NativeRaceWorld::RenderRearView(platform::frontend::Window& window,const camera::CameraFrame& primary,
        const float anchor[16],std::span<const DrivingShadowCaster> cars,std::string& error){
    if(!state_)return Fail(error,"native track world is not loaded");
    auto& state=*state_;void* const device=window.Device();
    if(!state.mirrorTexture.value &&
       (graphics::CreateImage(device,{{320,240},gpu::Format::BGRA8,1,1,1,true},&state.mirrorTexture.value)<0 ||
        graphics::GetTextureSurface(state.mirrorTexture.value,0,&state.mirrorSurface.value)<0 ||
        graphics::CreateSurface(device,{{320,240},gpu::Format::Depth24Stencil8,1,1,1,true},&state.mirrorDepth.value)<0))
        return Fail(error,"cannot create rear-view mirror target");
    const auto view=RearViewMatrix(anchor);
    state.mirrorFrame.projectionAngle=0x4e20;
    state.mirrorFrame.projectionBC=.75f;state.mirrorFrame.projectionC0=192;
    unsigned zero=0,published=0;
    camera::FramePublicationEnvironment publication{zero,zero,zero,published,nullptr};
    const unsigned step=std::bit_cast<unsigned>(float(primary.step));
    camera::PublishCameraFrame(state.mirrorFrame,view.data(),step,publication);
    SceneView mirror{};mirror.index=3;mirror.camera=&state.mirrorFrame;
    ViewProjectionPrefix projection{};ProjectionConfiguration config;config.extractFrustum=false;
    ViewProjection::Configure(projection,mirror,config,
        {false,int(window.Width()),int(window.Height()),320,240,int(window.Width()),int(window.Height())});
    Matrix nativeView,nativeProjection;
    graphics::MatrixMultiply(nativeView.data(),simulationToScenery.data(),&projection.view);
    graphics::MatrixMultiply(nativeProjection.data(),simulationToScenery.data(),&projection.viewProjection);
    float sceneryEye[3];std::memcpy(sceneryEye,state.mirrorFrame.unknown00+0x40,12);
    const float eye[]{-sceneryEye[1],sceneryEye[2],sceneryEye[0]};
    Object display,depth;
    if(graphics::GetBackBuffer(device,&display.value)<0 || graphics::GetDepthSurface(device,&depth.value)<0)
        return Fail(error,"cannot borrow rear-view restoration target");
    const auto saved=graphics::GetPipelineState(device);
    graphics::native::SetPerfPass(device,platform::perf::Pass::RearView);
    bool okay=graphics::SetRenderTarget(device,0,state.mirrorSurface.value)>=0 &&
        graphics::SetDepthSurface(device,state.mirrorDepth.value)>=0 &&
        graphics::SetViewport(device,{0,0,320,240,0,1})>=0 && graphics::Clear(device,0,nullptr,3,0,1,0)>=0;
    if(!okay)error="cannot bind rear-view mirror target";
    if(okay) {
        state.rearViewDrawing=true;
        okay=RenderView(window,nativeView.data(),nativeProjection.data(),eye,mirror.projectionScale,false,error);
        state.rearViewDrawing=false;
    }
    for(const auto& actor:cars){
        if(!okay)break;
        if(actor.helicopter&&actor.aircraftPose&&actor.aircraftPivot){
            okay=actor.helicopter->Render(window,*actor.aircraftPose,nativeView.data(),nativeProjection.data(),eye,error,*actor.aircraftPivot);
            continue;
        }
        if(!actor.renderer||!actor.vehicle)continue;
        const auto& pose=actor.vehicle->State();std::array<car::NativeVehicleMatrix,9> frames;
        frames[0]=pose.body;
        std::copy(pose.wheels.begin(),pose.wheels.end(),frames.begin()+1);
        std::copy(pose.brakes.begin(),pose.brakes.end(),frames.begin()+5);
        okay=actor.renderer->Render(window,frames,nativeView.data(),nativeProjection.data(),eye,error,
            pose.wheelAnchors,pose.modelPivot,pose.lightFlags|actor.lightFlags,0,actor.vehicle->ZoneDamage());
        if(okay)ObserveSkidRender(*actor.vehicle,eye);
    }
    // RenderRearView6DE300 calls VehicleFlareRenderer(view3,0,0).
    for(const auto& actor:cars){
        if(!okay)break;
        if(actor.renderer&&actor.vehicle)
            okay=actor.renderer->RenderEnvironmentFlares(window,*actor.vehicle,nativeView.data(),
                nativeProjection.data(),eye,3,mirror.projectionScale,actor.lightFlags,actor.blinkOffset,error);
    }
    const bool restored=graphics::SetRenderTarget(device,0,display.value)>=0 &&
        graphics::SetDepthSurface(device,depth.value)>=0 &&
        graphics::SetViewport(device,{0,0,window.Width(),window.Height(),0,1})>=0 &&
        graphics::SetPipelineState(device,saved)>=0;
    graphics::native::SetPerfPass(device,platform::perf::Pass::Scene);
    return (okay&&restored)||Fail(error,error.empty()?"cannot restore scene after rear-view rendering":error);
}
bool NativeRaceWorld::DrawXboxRearView(platform::frontend::Window& window,std::string& error){
    if(!state_)return Fail(error,"native track world is not loaded");
    auto& state=*state_;void* const device=window.Device();auto* const material=state.cubeMirrorMaterial;
    void* const mask=state.cubeMirrorTextures.Image(state.cubeMirrorMask);
    if(!material||!mask||!state.environmentTexture.value)return Fail(error,"Xbox rear-view resources are not prepared");
    // Same completed visual look as PublishXbox360Parameters, after treatment.
    if(!PublishNativeXboxCarTreatment(device,material,false))return Fail(error,"cannot publish Xbox rear-view treatment");
    auto* const diffuse=graphics::FindMaterialParameter(material,"diffusemap");
    auto* const environment=graphics::FindMaterialParameter(material,"EnvMapTex");
    if(graphics::MaterialSetTexture(material,diffuse,mask)<0 ||
       graphics::MaterialSetTexture(material,environment,state.environmentTexture.value)<0)
        return Fail(error,"cannot bind Xbox rear-view mask/cube");
    const auto quad=BuildXboxRearViewQuad(float(window.Width()),float(window.Height()),
        float(window.Width())/window.Height()>=16.f/9.f);
    const auto saved=graphics::GetPipelineState(device);
    auto pipeline=saved;pipeline.depth.test=false;pipeline.depth.write=false;
    bool okay=graphics::SetPipelineState(device,pipeline)>=0 &&
        graphics::SetSurfaceVertexLayout(device,graphics::SurfaceVertexLayout::PositionNormalColourUv2)>=0;
    unsigned passes=0;
    const bool begun=okay&&graphics::BeginMaterial(material,&passes,0)>=0;
    okay=begun&&passes!=0;
    for(unsigned pass=0;okay&&pass<passes;++pass){
        const bool active=graphics::BeginMaterialPass(material,pass)>=0;
        okay=active&&graphics::SubmitVertices(device,gpu::Primitive::TriangleStrip,
            4,quad.data(),sizeof(XboxRearViewVertex))>=0;
        if(active)okay=graphics::EndMaterialPass(material)>=0&&okay;
    }
    if(begun)okay=graphics::EndMaterial(material)>=0&&okay;
    okay=graphics::SetPipelineState(device,saved)>=0&&okay;
    return okay||Fail(error,"cannot submit native Xbox cubemap rear-view mirror");
}

bool NativeRaceWorld::DrawRearView(platform::frontend::Window& window,std::string& error){
    if(!state_||!state_->mirrorTexture.value)return Fail(error,"rear-view mirror was not rendered");
    // FrontendRenderer6E6E40: after treatment, before FE. Reset6C0A30 UVs
    // accompany reversed X corners450,190,190,450, with Y19..89.
    const float scale=float(window.Height())/480.f;
    const float left=float(window.Width())*.5f-130.f*scale,right=float(window.Width())*.5f+130.f*scale;
    const float top=19.f*scale,bottom=89.f*scale;
    using Vertex=platform::frontend::Vertex;
    const Vertex quad[]{
        {right,top,1,0xffffffffu,0,0},{left,top,1,0xffffffffu,1,0},{left,bottom,1,0xffffffffu,1,1},
        {right,top,1,0xffffffffu,0,0},{left,bottom,1,0xffffffffu,1,1},{right,bottom,1,0xffffffffu,0,1}};
    return window.Draw(quad,state_->mirrorTexture.value)||Fail(error,"cannot composite rear-view mirror");
}

bool NativeRaceWorld::RenderEffects(platform::frontend::Window& window,const float view[16],const float viewProjection[16],std::string& error) {
    if(!state_)return Fail(error,"native track world is not loaded");
    if(state_->worldEmitters.Groups().empty())return true;
    // Emitters store scenery-space positions. Both billboard axes and clip
    // coordinates must use the same space as the geometry they overlay.
    Matrix sceneryView,sceneryViewProjection;
    graphics::MatrixMultiply(sceneryView.data(),sceneryToSimulation.data(),view);
    graphics::MatrixMultiply(sceneryViewProjection.data(),sceneryToSimulation.data(),viewProjection);
    return state_->RenderParticles(window.Device(),sceneryView.data(),sceneryViewProjection.data(),error);
}
bool NativeRaceWorld::RenderRain(platform::frontend::Window& window,const camera::CameraFrame& camera,
        const float body[16],const float viewProjection[16],float seconds,bool paused,std::string& error) {
    if(!state_)return Fail(error,"native track world is not loaded");
    return state_->rain.Render(window,camera,body,viewProjection,state_->environment,seconds,paused,error);
}
bool NativeRaceWorld::RenderRainLens(platform::frontend::Window& window,std::string& error) {
    return state_?state_->rain.RenderLens(window,error):Fail(error,"native track world is not loaded");
}
bool NativeRaceWorld::RenderView(platform::frontend::Window& window,const float view[16],const float viewProjection[16],const float eye[3],float projectionScale,bool reflection,std::string& error,bool reflectionScenery,bool roadReflection){
    if(!state_)return Fail(error,"native track world is not loaded");
    auto& state=*state_;
    if(!state.RefreshFiltering(window.Device(),error))return false;
    const unsigned level=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::WorldLod);
    const unsigned shadowDetail=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::ShadowDetail);
    const bool roadReflectionEnabled=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::RoadReflection)!=0;
    // RenderState6CFCE0 supplies anisotropy for samplers whose effects only
    // declare their min/mag/mip filters, including Xbox road materials.
    for(unsigned unit=0;unit<state.textureUnits;++unit)
        if(graphics::SetSamplerProperty(window.Device(),unit,gpu::SamplerProperty::Anisotropy,
                state.textureFiltering.anisotropy)<0)
            return Fail(error,"cannot apply track texture filtering default");
    // Native scene treatment follows the requested profile while the complete
    // legacy material profile can still remain PC pending its own readiness.
    state.environment.SetXboxProfile(ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360);
    std::array<unsigned,5> consoleDraws{};
    unsigned deltaTreeDraws=0;
    const auto sceneryPosition=SceneryPoint(eye);
    Matrix sceneryViewProjection;
    graphics::MatrixMultiply(sceneryViewProjection.data(),sceneryToSimulation.data(),viewProjection);
    const auto saved=graphics::GetPipelineState(window.Device());bool okay=true;
    // PrepareBuckets731B80 and ReportLeaf729120 use the camera's authored
    // 32-unit cell in the 32x32 fine grid to consult chunk34107.
    const unsigned cell=((unsigned(int(sceneryPosition[1])>>5)&31)<<5)+(unsigned(int(sceneryPosition[0])>>5)&31);
    const auto visibleSections=state.archive.VisibleSections(sceneryPosition.data());
    const bool fineVisibility=state.archive.UseFineVisibility(sceneryPosition.data());
    const float simulationForward[]{view[2],view[6],view[10]};
    const auto direction=SceneryPoint(simulationForward);
    state.visible.clear();
    for(const auto& instance:state.instances){
        if(!instance.physicsVisible)continue;
        const bool skyModel=instance.models[0]==state.environment.SkyModel();
        if((reflection||roadReflection) && !reflectionScenery && !skyModel)continue;
        if(!skyModel && !(roadReflection?RoadViewDescriptor(instance.flags,shadowDetail<2):
            reflection?EnvironmentViewDescriptor(instance.flags,shadowDetail<2):MainViewDescriptor(instance.flags,shadowDetail<2)))continue;
        if(instance.section&&std::find(visibleSections.begin(),visibleSections.end(),instance.section)==visibleSections.end())continue;
        if(fineVisibility&&(instance.hiddenCells[cell>>3]&(1u<<(cell&7))))continue;
        const auto lookup=[&](unsigned slot)->State::Model* {
            auto found=state.models.find(instance.models[slot]);
            if(found==state.models.end())found=state.models.find(instance.models[1]);
            return found==state.models.end()?nullptr:found->second.get();
        };
        auto* model=lookup(0);
        if(!skyModel) {
            float distance=0;
            const int score=SceneryScore(instance,sceneryPosition,direction,projectionScale,distance);
            const auto lod=SelectSceneryViewLod(reflection,roadReflection,instance.flags);
            if(score<lod.minimumScore)continue;
            if(lod.slot!=~0u) {
                const auto found=state.models.find(instance.models[lod.slot]);
                model=found==state.models.end()?nullptr:found->second.get();
            }else {
                // ReportLeaf729120 selects slot 2 for both lower world LOD settings.
                const bool distant=model && model->source->unk_14>=0x28 &&
                    math::WithPrecision([&]<class Real> {
                        Real span=Real(model->source->lodSpan);
                        if(span<Real(6))span=Real(6);
                        const volatile Real ratio=Real(score)/span;
                        // Keep the original unordered branches and PC24 division.
                        return !(distance<25.f) && !(ratio>=Real(8.7f));
                    });
                if((level!=2 && level!=3)||distant)model=lookup(2);
            }
        }
        if(!model)continue;
        if(!skyModel&&!Visible(instance,sceneryViewProjection.data()))continue;
        state.visible.push_back({&instance,model,skyModel});
    }
    if(!reflection&&!roadReflection&&state.safehouseModel) {
        const auto model=state.models.find(state.safehouseModel->key);
        if(model!=state.models.end())for(const auto& marker:state.safehouseMarkers)
            if(marker.shown&&Visible(marker.instance,sceneryViewProjection.data()))
                state.visible.push_back({&marker.instance,model->second.get(),false});
    }
    const bool xboxGeometry=ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360;
    const bool primary=!reflection&&!roadReflection&&!state.rearViewDrawing;
    const float effectLevel=NativeWorldReflectEffectLevel(state.environment.SunDirection()[1],state.environment.SkyOpacity());
    state.worldReflectSequence.BeginPass();
    for(unsigned stage=0;stage<3 && okay;++stage)for(const auto& selected:state.visible){
        const auto& instance=*selected.instance;
        auto* model=selected.model;
        if(!(model->stageMask & (1u<<stage)))continue;
        const bool skyModel=selected.sky;
        Matrix world,worldView,wvp;
        graphics::MatrixMultiply(world.data(),instance.transform.data(),sceneryToSimulation.data());
        // PrepareLayerArguments 6DB310 places the dome at the view camera.
        if(skyModel){
            // SkyRenderer::PrepareLayerArguments scales views 18..23 before
            // submitting the dome. These faces have their own near/far planes.
            if(reflection)for(unsigned row=0;row<3;++row)
                for(unsigned column=0;column<3;++column)world[4*row+column]*=std::bit_cast<float>(0x3bd4fdf4u);
            std::copy_n(eye,3,world.data()+12);
        }
        graphics::MatrixMultiply(worldView.data(),world.data(),view);graphics::MatrixMultiply(wvp.data(),world.data(),viewProjection);
        const float determinant=world[0]*(world[5]*world[10]-world[6]*world[9])-world[1]*(world[4]*world[10]-world[6]*world[8])+world[2]*(world[4]*world[9]-world[5]*world[8]);
        alignas(16) float inverse[16],worldEye[]{eye[0],eye[1],eye[2],1},localEye[4];
        // PublishCameraVectors uses the transposed basis even on scaled scenery.
        camera::InvertRigidTransform_6bde60(inverse,world.data());
        graphics::Vec4Transform(localEye,worldEye,inverse);
        for(auto& owned:model->meshes){auto& mesh=*owned;
            if(xboxGeometry&&mesh.xboxResourcesPending)continue;
            if(mesh.Stage(xboxGeometry)!=stage)continue;
            const auto& geometry=*model->source;
            const unsigned diffuseSlot=mesh.source->textureSlots[0];
            const unsigned diffuseKey=xboxGeometry&&mesh.xboxRoad&&state.geometryOverlayReady?
                mesh.xboxGeometry.textureKeys[0]:diffuseSlot<geometry.textureKeys.size()?geometry.textureKeys[diffuseSlot]:0;
            auto* material=mesh.xboxRoad && ConfiguredGraphicsProfile()==GraphicsProfile::Xbox360
                ? mesh.xboxRoad : mesh.material;
            const unsigned colourMask=state.environment.EnvironmentColourMask(reflection,diffuseKey);
            // CommitMaterial replays this binding; retain the same mask in
            // both its parameter block and the explicit submitted pipeline.
            IntParameter(material,"ColorWriteMode",colourMask);
            if(auto* handle=graphics::FindMaterialParameter(material,"ReflectedTex")){
                // 6D71F0 publishes the primary road target. The producing
                // view must never sample its own render attachment.
                void* image=!roadReflection&&roadReflectionEnabled&&state.roadTexture.value?state.roadTexture.value:state.roadFallback.value;
                if(image && graphics::MaterialSetTexture(material,handle,image)<0){okay=false;error="cannot publish road reflection texture";break;}
            }
            if(auto* handle=graphics::FindMaterialParameter(material,"WindowReflection")) {
                // Shared shader publication 006D7400 uses the real named
                // resource, with GetTextureInfo(key,1,0)'s default fallback.
                void* image=state.WindowReflection();
                if(!image||graphics::MaterialSetTexture(material,handle,image)<0) {
                    okay=false;error="missing world WindowReflection resource";break;
                }
            }
            state.environment.Publish(material,inverse,state.archive.Textures(),mesh.sky,geometry.key,diffuseKey,material==mesh.xboxRoad);
            const auto& animation=material==mesh.xboxRoad?mesh.xboxUvAnimation:mesh.uvAnimation;
            if(animation.kind!=0) {
                if(auto* offset=graphics::FindMaterialParameter(material,"TextureOffset")) {
                    const auto uv=SampleTextureUvOffset(animation,copy::publishedWorldClockTicks);
                    graphics::MaterialSetVector(material,offset,uv.data());
                    Matrix textureTransform=identity;
                    textureTransform[8]=uv[0];textureTransform[9]=uv[1];
                    MatrixParameter(material,"TextureOffsetMatrix",textureTransform.data());
                }
            }
            if(xboxGeometry&&mesh.xboxRoad&&mesh.xboxGeometry.shader==6)
                state.environment.PublishTree(material);
            const bool doubleSided=material==mesh.xboxRoad?mesh.xboxDoubleSided:mesh.doubleSided;
            IntParameter(material,"Cull_Mode",unsigned(mesh.sky||doubleSided?gpu::CullMode::None:determinant<0?gpu::CullMode::Clockwise:gpu::CullMode::CounterClockwise));
            MatrixParameter(material,"WorldViewProj",wvp.data());MatrixParameter(material,"WorldView",worldView.data());MatrixParameter(material,"World",world.data());VectorParameter(material,"LocalEyePos",localEye);
            const bool shadowed=shadowDetail!=0 &&
                state.shadowDepth.value&&!reflection&&!roadReflection&&!mesh.sky&&
                (material==mesh.xboxRoad||mesh.shadowTechnique);
            const unsigned shader=xboxGeometry&&mesh.xboxRoad&&state.geometryOverlayReady?
                mesh.xboxGeometry.shader:mesh.source->shaderIndex;
            // ASI100324E8/10035CBC publishes this reader-stage word on the
            // actual primary Xbox worldreflect owner, independently of texkill.
            if(primary && material==mesh.xboxRoad && shader==1)
                FloatParameter(material,"ShadowAlphaMin",.5f);
            unsigned lane=0;
            if(shader==1) {
                const bool sorted=material==mesh.xboxRoad?mesh.xboxSorted:mesh.sorted;
                const float depth=primary?NativeWorldReflectDepth(instance.transform.data(),
                    mesh.source->minimum,mesh.source->maximum,sceneryViewProjection.data()):0;
                lane=state.worldReflectTechniques.Lane(primary,shadowDetail,sorted,effectLevel,depth);
            }
            const int selectedTechnique=state.worldReflectSequence.Observe(state.worldReflectTechniques,shader,lane,primary);
            if(shader==1) {
                // 6E0200 selects a supported PC index for this record; the
                // prepared profile then maps that descriptor by its owner/name.
                const auto& choices=mesh.worldReflectChoices[material==mesh.xboxRoad?1:0];
                auto* technique=selectedTechnique>=0 && unsigned(selectedTechnique)<choices.size()?
                    choices[selectedTechnique]:nullptr;
                if(!technique || graphics::SelectTechnique(material,technique)<0) {
                    okay=false;error="cannot select authored worldreflect record technique";break;
                }
            } else if(material==mesh.material){
                auto* technique=shadowed?mesh.shadowTechnique:mesh.ordinaryTechnique;
                if(technique&&graphics::SelectTechnique(material,technique)<0){okay=false;break;}
            }
            IntParameter(material,"ShadowMapEnabled",shadowed);
            // ASI10032514/10035CDF: the colour pass reads with -0.01;
            // the independent depth producer uses the writing phase instead.
            if(material==mesh.xboxRoad)FloatParameter(material,"ShadowMapBias",-0.01f);
            if(shadowed){
                Matrix shadow;
                graphics::MatrixMultiply(shadow.data(),instance.transform.data(),state.shadowTextureProjection.data());
                MatrixParameter(material,"ShadowTransform",shadow.data());
                FloatParameter(material,"ShadowMapScaleX",1.f/state.shadowWidth);
                FloatParameter(material,"ShadowMapScaleY",1.f/state.shadowHeight);
                FloatParameter(material,"ShadowMapScale",1.f/state.shadowWidth);
                FloatParameter(material,"InvShadowStrength",.100000024f);
                TextureParameter(material,"ShadowMap",state.shadowDepth.value);
            }
            unsigned passes=0;if(graphics::BeginMaterial(material,&passes,0)<0){okay=false;break;}
            for(unsigned pass=0;pass<passes && okay;++pass){if(graphics::BeginMaterialPass(material,pass)<0){okay=false;break;}
                auto pipeline=graphics::GetPipelineState(window.Device());pipeline.depth.test=!mesh.sky;
                // trees.fx has an opaque Z-writing phase followed by its
                // authored alpha-blend phase with Z writes disabled.
                if(!(xboxGeometry&&mesh.xboxRoad&&mesh.xboxGeometry.shader==6))
                    pipeline.depth.write=!(xboxGeometry&&mesh.xboxRoad?mesh.xboxTransparent:mesh.transparent)&&!mesh.sky;
                pipeline.blend.colourMask=colourMask;pipeline.fragment.alphaCompare=gpu::Compare::Greater;
                const auto& source=*mesh.source;
                okay=graphics::SetPipelineState(window.Device(),pipeline)>=0&&graphics::SetVertexDeclaration(window.Device(),mesh.declaration)>=0&&graphics::SetStreamSource(window.Device(),0,model->buffers[source.vertexBuffer].value,0,mesh.format.stride)>=0&&graphics::SetIndices(window.Device(),model->indices.value)>=0&&graphics::SubmitIndexed(window.Device(),gpu::Primitive::Triangles,0,source.indexOffset,source.indexCount,mesh.minimum,mesh.vertices)>=0;
                if(okay&&material==mesh.xboxRoad)++consoleDraws[source.shaderIndex==0?0:source.shaderIndex==3?1:source.shaderIndex==5?3:mesh.sky?4:2];
                if(okay&&material==mesh.xboxRoad&&mesh.xboxGeometry.shaderChanged&&mesh.xboxGeometry.shader==6)++deltaTreeDraws;
                okay=graphics::EndMaterialPass(material)>=0&&okay;
            }
            okay=graphics::EndMaterial(material)>=0&&okay;
        }
    }
    if(okay && !reflection && !roadReflection)
        okay=state.RenderSkids(window.Device(),view,sceneryViewProjection.data(),eye,projectionScale,error);
    okay=graphics::SetPipelineState(window.Device(),saved)>=0&&okay;
    if(okay&&deltaTreeDraws&&!state.geometryDeltaReported){
        LogInfo("Native Xbox geometry delta draws: tree=%u",deltaTreeDraws);
        state.geometryDeltaReported=true;
    }
    if(okay&&!reflection&&!state.xboxWorldReported&&
       (consoleDraws[0]||consoleDraws[1]||consoleDraws[2]||consoleDraws[3])) {
        LogInfo("Native Xbox world material draws: world=%u normal=%u reflection=%u glass=%u sky=%u",
            consoleDraws[0],consoleDraws[1],consoleDraws[2],consoleDraws[3],consoleDraws[4]);
        state.xboxWorldReported=true;
    }
    if(!okay) {
        if(error.empty())error="cannot submit native track world geometry";
        return false;
    }
    return true;
}
}
