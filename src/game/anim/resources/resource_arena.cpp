#include "game/anim/resources/resource_arena.h"
#include "game/anim/resources/scene_resource_state.h"
#include "game/memory/runtime_memory.h"
#include "game/anim/resources/scene_loader.h"

#include "game/file/archives/resource_file.h"
#include "game/file/bfile_system.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

containers::RingLinks* RegisteredAnimationResources() {
    return OpaqueAt<containers::RingLinks>(NFS_AT(data_0090DAE0));
}

__attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
containers::RingLinks* NFS_THISCALL DrainAnimationResourceRing(void* storage) {
    return static_cast<containers::RingLinks*>(storage)->ClearRuntimeNodes();
}

void ReleaseAnimationResources() { DrainAnimationResourceRing(RegisteredAnimationResources()); }

int InitializeAnimationResourceRing() {
    containers::RingLinks::InitializeSentinel(RegisteredAnimationResources());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseAnimationResources);
}

}  // namespace

// Invocation state, not an overlay of the arena or the ResourceFile. Globals
// remain live across provider callbacks; they are never captured here.
struct AnimationResourceArena::Registration {
    void* description;
    unsigned size;
    void* object;
    void* record;

    void CreateResource();
    void BeginResourceLoad();
    void PublishRecord();
    void AdvanceCursor();
};

__attribute__((noipa, force_align_arg_pointer))
void AnimationResourceArena::Registration::CreateResource() {
    size = static_cast<unsigned>(
        ::nfs::file::GetSize(static_cast<const char*>(description)));
    object =
        ::nfs::file::ResourceFile::Create(
            reinterpret_cast<const char*>(description), 5, 0, 0, static_cast<unsigned>(size));
}

__attribute__((noipa, force_align_arg_pointer))
void AnimationResourceArena::Registration::BeginResourceLoad() {
    At<unsigned>(object, 0x3c) = SceneArena().cursor;
    static_cast<::nfs::file::ResourceFile*>(object)->SetAllocation(
        0, static_cast<const char*>(description));
    static_cast<::nfs::file::ResourceFile*>(object)->BeginLoad(
        &AnimationSceneLoader::ResourceLoaded, 0);
}

__attribute__((noipa, force_align_arg_pointer))
void AnimationResourceArena::Registration::PublishRecord() {
    // The 0x14 record stores link words, object, starting cursor and kind.
    // Allocation failure deliberately reaches the original unchecked splice.
    record = ::nfs::memory::runtime::Allocate(0x14u);
    if (record != nullptr) {
        At<unsigned>(record, 0x0c) = SceneArena().cursor;
        At<void*>(record, 0x08) = object;
        At<unsigned>(record, 0x10) = SceneArena().allocationMode;
    }

    auto* const ring = RegisteredAnimationResources();
    void* const previous = ring->previous;
    At<void*>(previous, 0x00) = record;
    ring->previous = record;
    At<void*>(record, 0x04) = previous;
    At<void*>(record, 0x00) = ring;
}

__attribute__((noipa, force_align_arg_pointer))
void AnimationResourceArena::Registration::AdvanceCursor() {
    const unsigned cursor = SceneArena().cursor + size;
    SceneArena().cursor = cursor;
    const unsigned slack = cursor & 0xfu;
    if (slack != 0) {
        SceneArena().cursor += 0x10u - slack;
    }
}

// 44A530: cdecl, one description word, no consumed result.
__attribute__((noipa, force_align_arg_pointer))
void AnimationResourceArena::Register(void* description) {
    Registration registration;
    registration.description = description;
    registration.CreateResource();
    registration.BeginResourceLoad();
    registration.PublishRecord();
    registration.AdvanceCursor();
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0044a530, nfs::anim::AnimationResourceArena::Register);
NFS_DIAGNOSTIC_CODE(0x0044a530, nfs::anim::AnimationResourceArena::Register);
NFS_BIND_CODE(0x0044d740, nfs::anim::DrainAnimationResourceRing);
NFS_DIAGNOSTIC_CODE(0x0044d740, nfs::anim::DrainAnimationResourceRing);
NFS_BIND_CODE(0x00884a90, nfs::anim::InitializeAnimationResourceRing);
NFS_DIAGNOSTIC_CODE(0x00884a90, nfs::anim::InitializeAnimationResourceRing);
