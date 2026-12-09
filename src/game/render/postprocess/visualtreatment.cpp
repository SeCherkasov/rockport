#include "game/render/postprocess/visual_treatment.h"

#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* NFS_THISCALL IVisualTreatment_IVisualTreatment(void* self);
}  // namespace nfs::attrib
namespace nfs::render {
void NFS_THISCALL BindParameters_6d4dc0(void* self);
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);
}  // namespace nfs::render
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



// 0x006DC350 -- the constructor over IVisualTreatment's (0x0074B8B0, ours in
// attrib/boundhandles.cpp). Called from 0x006DFAF0.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0074B8B0 IVisualTreatment_IVisualTreatment -- thiscall, answers `this`.
using BaseCtorFn = void* NFS_THISCALL(void* self);
// 0x00460BF0 bStringHash and 0x00503400 GetTextureInfo, both cdecl.
using StringHashFn = unsigned(const char* text);
using TextureInfoFn = void*(unsigned hash, int first, int second);
// 0x006D4DC0 -- thiscall, bare `ret`.
using SetUpFn = void NFS_THISCALL(void* self);

}  // namespace

// 0x006DC350, 99 bytes. thiscall, bare `ret`, answers the object. The base
// is built first, the texture record named "UVESVIGNETTE" (0x008AFED8) goes
// to +0x1F0, and 0x006D4DC0 runs over the object. The exception frame the
// original opens so a throw would undo the base is not reproduced: this
// module is built without exceptions.
void* NFS_THISCALL ConstructVisualTreatment_6dc350(void* self) {
    ::nfs::Named<BaseCtorFn>(&::nfs::attrib::IVisualTreatment_IVisualTreatment)(self);
    const unsigned hash = ::nfs::Named<StringHashFn>(&::nfs::str::Hash)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008AFED0, __builtin_offsetof(::nfs::copy::Rdata_008AFED0, field_08))));
    At<void*>(self, 0x1f0u) =
        ::nfs::Named<TextureInfoFn>(&::nfs::render::GetTextureInfo_503400)(hash, 1, 0);
    ::nfs::Named<SetUpFn>(&::nfs::render::BindParameters_6d4dc0)(self);
    return self;
}

namespace {

struct TreatmentConstruction {
    void* volatile pending;
    VisualTreatment* result;
};

void ConstructTreatment(void* payload) {
    auto& construction = *static_cast<TreatmentConstruction*>(payload);
    construction.result = static_cast<VisualTreatment*>(
        ConstructVisualTreatment_6dc350(construction.pending));
    construction.pending = nullptr;
}

void ReleaseUnbuiltTreatment(void* payload) {
    auto& construction = *static_cast<TreatmentConstruction*>(payload);
    if (void* const block = construction.pending; block != nullptr) {
        memory::runtime::Release(block);
    }
}

}  // namespace

__attribute__((noipa, force_align_arg_pointer)) VisualTreatment* VisualTreatment::Acquire() {
    VisualTreatment* volatile& published = Publication();
    if (VisualTreatment* const held = published; held != nullptr) return held;

    TreatmentConstruction construction{memory::runtime::Allocate(0x240), nullptr};
    if (construction.pending != nullptr) {
        // The only unwind credit is this allocation until the constructor returns.
        platform::RunWithRuntimeCleanup(ConstructTreatment, ReleaseUnbuiltTreatment,
                                        &construction);
    }
    published = construction.result;
    return construction.result;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006dc350, nfs::render::ConstructVisualTreatment_6dc350);
NFS_DIAGNOSTIC_CODE(0x006dc350, nfs::render::ConstructVisualTreatment_6dc350);

NFS_BIND_CODE(0x006dfaf0, nfs::render::VisualTreatment::Acquire);
NFS_DIAGNOSTIC_CODE(0x006dfaf0, nfs::render::VisualTreatment::Acquire);
