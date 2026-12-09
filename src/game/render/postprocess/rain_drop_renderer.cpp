#include "game/render/shaders/xbox360_parameters.h"
#include "platform/runtime_cleanup.h"
#include "platform/render/materials.h"
#include "game/render/postprocess/xbox360_rain.h"
#include "game/render/scene/scene_view.h"
#include "game/render/textures/profile_textures.h"
#include "game/render/profiles/graphics_profile_runtime.h"
#include "platform/render/native.h"
#include "game/string/string.h"
#include <array>
#include <cstring>
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/render/original_data/split_record_addresses.h"
#include "game/render/postprocess/rain_drop_renderer.h"
#include "game/render/shaders/xbox360_weather_parameters.h"
#include "game/render/shaders/shader_texture_state.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/passes/fullscreen_pass_renderer.h"
#include "game/render/postprocess/surface_filter_kernels.h"
#include "game/frontend/widescreen.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned Hash(const char* text);
}

namespace nfs::render {

void* GetTextureInfo_503400(unsigned,int,int);

struct __attribute__((may_alias)) RainDropRenderer::Vertex {
    union { float volatile x; unsigned volatile xWord; };
    union { float volatile y; unsigned volatile yWord; };
    float volatile z;
    unsigned volatile colour;
    float volatile u, v;
};

struct __attribute__((may_alias)) RainDropRenderer::Drop {
    float volatile x;
    float volatile size;
    float volatile fade;
    float volatile y;
};

struct RainDropRenderer::Workspace {
    // Offsets are relative to native ESP after saving ESI/EDI. BeginMaterial
    // receives sample at +0x0c; the same cell later holds the drop extent.
    // Keep the neighbouring callback-visible drop, vector and quad storage.
    unsigned unknown00[2];
    float volatile top;
    union Sample { unsigned passes; float extent; } sample;
    float volatile left;
    Drop drop;
    struct ShaderVector { float volatile x, y, z, w; } vector;
    Vertex quad[4];
};

namespace {

template <class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

template <class T>
volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0), offset);
}

using EffectCallback = void NFS_THISCALL(void* self);
using TextureInfo = void*(unsigned hash, unsigned create, unsigned flags);
using ReadDrop = void NFS_THISCALL(void* self, int index, float* x,
                                  float* y, float* fade, float* size,
                                  unsigned* extra);

void* Device() {
    return Global<void*>(NFS_AT(bss_00982BDC));
}

void* DropList() {
    return Global<void*>(NFS_AT(bss_00919650, 0x68));
}

void SetTexture(void* effect, unsigned handleOffset, unsigned texture) {
    void* const fx = At<void*>(effect, 0x48);
    const unsigned handle = At<unsigned>(At<void*>(effect, 0x44), handleOffset);
    ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(handle)), reinterpret_cast<void*>(texture));
}

long double Wide(float value) { return value; }

float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}

}  // namespace

void RainDropRenderer::Render(unsigned char direct) {
    static_assert(sizeof(Vertex) == 0x18);
    static_assert(sizeof(Drop) == 0x10);
    static_assert(__builtin_offsetof(Workspace, top) == 0x08);
    static_assert(__builtin_offsetof(Workspace, sample) == 0x0c);
    static_assert(__builtin_offsetof(Workspace, left) == 0x10);
    static_assert(__builtin_offsetof(Workspace, drop) == 0x14);
    static_assert(__builtin_offsetof(Workspace, vector) == 0x24);
    static_assert(__builtin_offsetof(Workspace, quad) == 0x34);
    static_assert(sizeof(Workspace) == 0x94);
    if (platform::render::native::ActiveGraphicsProfile(Device()) == GraphicsProfile::Xbox360) {
        auto* owner = xbox360::GetRainOwner(Device());
        if (!owner || !owner->Ready()) {
            profiles::FailGraphicsProfileRuntime(Device(),"Xbox rain owner unavailable");
            return;
        }
        bool populated=false;
        for (unsigned index=1;index<=2;++index) {
            const void* list=SceneViewRegistry::Get(index)->unknown68;
            int count=0;
            if (list) std::memcpy(&count,list,sizeof(count));
            populated |= count>0;
        }
        if (!populated) return;
        const unsigned source = CopyScene(direct);
        platform::render::ImageInfo info{};
        if (platform::render::GetTextureInfo(reinterpret_cast<void*>(source),0,&info)<0 ||
            !owner->Draw(reinterpret_cast<void*>(source),info.size.width,info.size.height))
            profiles::FailGraphicsProfileRuntime(Device(),"Xbox rain source draw failed");
        return;
    }
    if (At<int>(DropList(), 0) == 0) return;

    // Native snapshots the low argument byte before its first callback.
    const unsigned source = CopyScene(direct);
    alignas(16) Workspace work;
    void* const effect = Begin(source, work);
    RenderDrops(effect, work);
    Finish(effect);
}

unsigned RainDropRenderer::CopyScene(unsigned char direct) {
    const int index = Global<int>(NFS_AT(bss_00982C60));
    void* target;
    if (direct == 0) {
        const int next = static_cast<int>(static_cast<unsigned>(index) + 1u) % 2;
        target = Global<void*>(shader_texture_state::SurfaceAddress() + next * 4);
        Global<int>(NFS_AT(bss_00982C60)) = next;
    } else {
        target = Global<void*>(NFS_AT(bss_00982A28));
    }
    const unsigned source = Global<unsigned>(
        shader_texture_state::TextureAddress() + static_cast<unsigned>(index) * 4u);
    FullscreenPassRenderer::RenderTaps(
        target, reinterpret_cast<void*>(source), 1,
        &SurfaceFilterKernels::Copy(), 0);
    ::nfs::platform::render::SetRenderTarget(Device(), 0, target);
    ::nfs::platform::render::SetDepthSurface(Device(), nullptr);
    return source;
}

void* RainDropRenderer::Begin(unsigned source, Workspace& work) {
    void* const effect = ShaderRegistry::ReadVolatile(14);
    Global<void*>(NFS_AT(bss_00982C80)) = effect;
    Slot<EffectCallback>(effect, 0x4)(effect);
    const unsigned declaration = At<unsigned>(effect, 0x4c);
    ::nfs::platform::render::SetVertexDeclaration(Device(), reinterpret_cast<void*>(declaration));
    void* const fx = At<void*>(effect, 0x48);
    ::nfs::render::BeginMaterialWithXbox360Parameters(static_cast<::nfs::platform::render::Material*>(fx),static_cast<unsigned*>(&work.sample.passes), 0);
    for (auto& vertex : work.quad) vertex.colour = 0xffffffffu;
    SetTexture(effect, 0x22c, source);
    auto* const material = static_cast<::nfs::platform::render::Material*>(
        At<void*>(effect, 0x48));
    (void)::nfs::render::xbox360_weather_parameters::PublishDistortionBackground(
        *material, reinterpret_cast<void*>(source));
    const unsigned hash = ::nfs::Named<unsigned(const char*)>(&::nfs::str::Hash)(
        reinterpret_cast<const char*>(NFS_AT_INT(rainDropTextureName)));
    void* const info = ::nfs::CodeAt<TextureInfo>(0x00503400u)(hash, 1, 0);
    SetTexture(effect, 0x2cc, At<unsigned>(At<void*>(info, 0), 0x18));
    return effect;
}

void RainDropRenderer::RenderDrops(void* effect, Workspace& work) {
    void* list = DropList();
    int count = At<int>(list, 0);
    int index = 0;
    while (index < count) {
        work.drop.fade = 0.0f;
        work.drop.size = 1.0f;
        ::nfs::CodeAt<ReadDrop>(0x0073cfa0u)(
            list, index, const_cast<float*>(&work.drop.x),
            const_cast<float*>(&work.drop.y), const_cast<float*>(&work.drop.fade),
            const_cast<float*>(&work.drop.size), nullptr);
        const long double fade = Wide(work.drop.fade) *
            Global<const float>(NFS_AT(sharedFloat3));
        void* fx = At<void*>(effect, 0x48);
        const unsigned handle = At<unsigned>(At<void*>(effect, 0x44), 0xa74);
        ::nfs::platform::render::MaterialSetFloat(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(handle)), Narrow(fade));
        PlaceDrop(effect, work);
        BuildQuad(work);

        fx = At<void*>(Global<void*>(NFS_AT(bss_00982C80)), 0x48);
        ::nfs::platform::render::CommitMaterial(static_cast<::nfs::platform::render::Material*>(fx));
        fx = At<void*>(effect, 0x48);
        ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(fx), 0);
        ::nfs::platform::render::SubmitVertices(Device(), ::nfs::platform::render::gpu::Primitive::TriangleStrip, 4u, work.quad, sizeof(Vertex));
        fx = At<void*>(effect, 0x48);
        ::nfs::platform::render::EndMaterialPass(static_cast<::nfs::platform::render::Material*>(fx));
        list = DropList();
        count = At<int>(list, 0);
        ++index;
    }
}

void RainDropRenderer::PlaceDrop(void* effect, Workspace& work) {
    const long double x = Wide(work.drop.x);
    const long double doubledX = x + x;
    void* const fx = At<void*>(effect, 0x48);
    void* const handles = At<void*>(effect, 0x44);
    work.left = Narrow(doubledX - Global<const float>(NFS_AT(sharedUnitAndBaseInterface)));
    const long double y = Wide(work.drop.y);
    const long double doubledY = y + y;
    work.top = Narrow(Wide(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) - doubledY);
    const long double span = Wide(work.drop.size) *
        Global<const float>(NFS_AT(sharedFloat0p12));
    At<float>(&work.sample, 0) = Narrow(span);
    const long double shift = Wide(Global<const float>(NFS_AT(sharedFloatQuarter))) * span;
    work.vector.x = Narrow(Wide(work.drop.x) - shift);
    work.vector.y = Narrow(shift + work.drop.y);
    work.vector.z = Narrow(span);
    work.vector.w = Narrow(-span);
    const unsigned handle = At<unsigned>(handles, 0xa4c);
    ::nfs::platform::render::MaterialSetVector(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(handle)), &work.vector);
    const float localCenter[4] = {
        work.vector.x, work.vector.y, work.vector.z, work.vector.w};
    (void)::nfs::render::xbox360_weather_parameters::PublishLocalCenter(
        *static_cast<::nfs::platform::render::Material*>(fx), localCenter);
}

void RainDropRenderer::BuildQuad(Workspace& work) {
    // The vector callback can alter the shared extent and placement cells.
    // WidescreenFix 0x006D480D/0x006D482B, RainDropletsScale=0.5.
    const float right = Narrow(Wide(At<float>(&work.sample, 0)) *
        (0.5f / ::nfs::frontend::widescreen::Aspect()) + work.left);
    const unsigned top = At<unsigned>(const_cast<float*>(&work.top), 0);
    const unsigned left = At<unsigned>(const_cast<float*>(&work.left), 0);
    const float bottom = Narrow(Wide(At<float>(&work.sample, 0)) * 0.5f + work.top);
    work.quad[1].x = right;
    work.quad[0].xWord = left;
    work.quad[0].yWord = top;
    work.quad[0].z = 0.0f;
    work.quad[0].u = 0.0f;
    work.quad[0].v = 0.0f;
    work.quad[2].y = bottom;
    work.quad[1].yWord = top;
    work.quad[1].z = 0.0f;
    work.quad[3].x = right;
    work.quad[1].u = 1.0f;
    work.quad[1].v = 0.0f;
    work.quad[3].y = bottom;
    work.quad[2].xWord = left;
    work.quad[2].z = 0.0f;
    work.quad[2].u = 0.0f;
    work.quad[2].v = 1.0f;
    work.quad[3].z = 0.0f;
    work.quad[3].u = 1.0f;
    work.quad[3].v = 1.0f;
}

void RainDropRenderer::Finish(void* effect) {
    ::nfs::platform::render::SetPipelineProperty(Device(), ::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1);
    ::nfs::platform::render::SetPipelineProperty(Device(), ::nfs::platform::render::gpu::PipelineProperty::DepthTest, 1);
    Slot<EffectCallback>(effect, 0x8)(effect);
    void* const fx = At<void*>(effect, 0x48);
    ::nfs::platform::render::EndMaterial(static_cast<::nfs::platform::render::Material*>(fx));
    Global<unsigned>(NFS_AT(bss_00982C80)) = 0;
}

// 0x006D4620: cdecl, one stack word, bare return. Only its low byte is
// consumed, before the first callback, so a snapshot is sufficient.
void DrawRaindrops_6d4620(unsigned char direct) {
    RainDropRenderer::Render(direct);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d4620, nfs::render::DrawRaindrops_6d4620);
NFS_DIAGNOSTIC_CODE(0x006d4620, nfs::render::DrawRaindrops_6d4620);

namespace nfs::render::xbox360 {
namespace {
namespace api=platform::render;
template<class Operation,class Cleanup>
void RainWithCleanup(Operation& operation,Cleanup& cleanup) {
    struct Scope { Operation* operation; Cleanup* cleanup; } scope{&operation,&cleanup};
    platform::RunWithRuntimeCleanup(
        [](void* value){(*static_cast<Scope*>(value)->operation)();},
        [](void* value){(*static_cast<Scope*>(value)->cleanup)();},&scope);
}
template<class T> T RainRead(const void* base,unsigned offset) {
    T value;
    std::memcpy(&value,static_cast<const unsigned char*>(base)+offset,sizeof(value));
    return value;
}
void* RainTexture(const void* record) {
    if (!record) return nullptr;
    const void* platform=RainRead<const void*>(record,0);
    return platform?RainRead<void*>(platform,0x18):nullptr;
}
}
struct RainOwner::State {
    void* device;
    api::Material* material=nullptr;
    void* declaration=nullptr;
    bool textures=false;
    std::array<RainDrawRecord,128> records{};
    explicit State(void* d):device(d) {}
    ~State() {
        if (material) api::ReleaseMaterial(material);
        if (declaration) api::ReleaseObject(declaration);
    }
};
RainOwner::RainOwner(void* device):state_(std::make_unique<State>(device)) {}
RainOwner::~RainOwner()=default;
bool RainOwner::Prepare(api::SharedMaterialParameters* shared) {
    auto& s=*state_;
    if (s.material && s.declaration) return true;
    if (!s.material && api::CreateProfileMaterial(s.device,GraphicsProfile::Xbox360,"particles",shared,&s.material)<0)
        return false;
    bool selected=false;
    for (unsigned i=0;i<api::TechniqueCount(s.material);++i) {
        auto* technique=api::TechniqueAt(s.material,i);
        const char* name=api::TechniqueName(technique);
        if (name && std::strcmp(name,"onscreen_distort")==0) {
            selected=api::SelectTechnique(s.material,technique)>=0;
            break;
        }
    }
    if (!selected) return false;
    for (const char* name:{"diffusemap","OpacityMap","DistortionBackground","BaseAlphaRef","LocalCenter"})
        if (!api::FindMaterialParameter(s.material,name)) return false;
    using Attribute=api::gpu::VertexAttribute;
    const api::VertexElement elements[]={
        {{0,0,0,3,Attribute::Type::Float,false,false},0,0},
        {{0,12,2,4,Attribute::Type::Byte,true,true},10,0},
        {{0,16,3,2,Attribute::Type::Float,false,false},5,0},
    };
    return s.declaration || api::CreateVertexDeclaration(s.device,elements,&s.declaration)>=0;
}
bool RainOwner::PrepareTextures() {
    auto& s=*state_;
    if (!s.material) return false;
    s.textures=false;
    for (unsigned input=0;input!=2;++input) {
        const char* resource=input==0?"RAINDROPPC":"ONSCREENRAINDROPALPHA";
        const char* parameter=input==0?"diffusemap":"OpacityMap";
        const unsigned key=str::Hash(resource);
        void* baseline=input==0?GetTextureInfo_503400(key,0,0):nullptr;
        void* texture=RainTexture(ResolvePreparedProfileTexture(key,baseline));
        if (!texture || api::MaterialSetTexture(s.material,api::FindMaterialParameter(s.material,parameter),texture)<0)
            return false;
    }
    s.textures=true;
    return true;
}
bool RainOwner::Ready()const { return state_->material && state_->declaration && state_->textures; }
bool RainOwner::Draw(void* background,unsigned width,unsigned height) {
    if (!Ready() || !background || !width || !height) return false;
    auto& s=*state_;
    const auto saved=api::GetPipelineState(s.device);
    bool ok=true,materialActive=false,passActive=false;
    auto cleanup=[&] {
        if (passActive) { passActive=false; ok &= api::EndMaterialPass(s.material)>=0; }
        if (materialActive) { materialActive=false; ok &= api::EndMaterial(s.material)>=0; }
        ok &= api::SetPipelineState(s.device,saved)>=0;
        ok &= api::SetViewport(s.device,{0,0,width,height,0,1})>=0;
    };
    auto operation=[&] {
        unsigned passes=0;
        if (api::BeginMaterial(s.material,&passes,0)<0) { ok=false; return; }
        materialActive=true;
        ok=passes==1 && api::SetVertexDeclaration(s.device,s.declaration)>=0;
        // ASI0x1003e50a/0x1003e51c explicitly disable Z-write and Z-test.
        ok &= api::SetPipelineProperty(s.device,api::gpu::PipelineProperty::DepthWrite,0)>=0;
        ok &= api::SetPipelineProperty(s.device,api::gpu::PipelineProperty::DepthTest,0)>=0;
        auto* alpha=api::FindMaterialParameter(s.material,"BaseAlphaRef");
        auto* center=api::FindMaterialParameter(s.material,"LocalCenter");
        ok &= api::MaterialSetTexture(s.material,api::FindMaterialParameter(s.material,"DistortionBackground"),background)>=0;
        for (unsigned index=1;index<=2 && ok;++index) {
            const auto& view=*SceneViewRegistry::Get(index);
            const void* list=view.unknown68;
            if (!list) continue;
            const int count=RainRead<int>(list,0);
            // Source storage has128records. Reject overflow instead of reproducing
            // its count increment past capacity and the subsequent out-of-bounds draw.
            if (count>128) { ok=false; break; }
            int viewWidth=640,viewHeight=480; // explicit source fallback1004ca68/64
            if (const void* surface=view.unknown60) {
                viewWidth=RainRead<int>(surface,0x14);
                viewHeight=RainRead<int>(surface,0x18);
            }
            for (int i=0;i<count;++i) {
                const auto* raw=static_cast<const unsigned char*>(list)+unsigned(i)*0x1c;
                RainRecordInput input{RainRead<float>(raw,4),RainRead<float>(raw,8),
                    RainRead<float>(raw,0xc),RainRead<float>(raw,0x10),RainRead<float>(raw,0x14),
                    RainRead<int>(raw,0x1c),viewWidth,viewHeight,height};
                if (!BuildRainDrawRecord(s.records[unsigned(i)],input)) { ok=false; break; }
            }
            if (!ok) break;
            // Source0x1003e57d..0x1003e5b8 offsets the second-view viewport.
            ok &= api::SetViewport(s.device,{0,index==2?height/2:0,width,height,0,1})>=0;
            for (int i=0;i<count && ok;++i) {
                const auto& record=s.records[unsigned(i)];
                ok &= api::MaterialSetVector(s.material,alpha,record.baseAlphaRef)>=0;
                ok &= api::MaterialSetVector(s.material,center,record.localCenter)>=0;
                // BeginMaterialPass applies the updated drop parameters. There
                // is no active pass to commit before it, or after the prior drop.
                if (!ok || api::BeginMaterialPass(s.material,0)<0) { ok=false; break; }
                passActive=true;
                const bool submitted=api::SubmitVertices(s.device,api::gpu::Primitive::TriangleStrip,4,record.quad,sizeof(RainVertex))>=0;
                passActive=false;
                ok &= api::EndMaterialPass(s.material)>=0 && submitted;
            }
        }
    };
    // Native draw allocation can unwind through the compatibility EH runtime.
    // Restore material/pass state as well as raster state on either exit path.
    RainWithCleanup(operation,cleanup);
    return ok;
}
} // namespace nfs::render::xbox360
