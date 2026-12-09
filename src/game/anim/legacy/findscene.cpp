#include "game/anim/legacy/canimplayer.h"
#include <cstring>
#include "core/hook.h"
#include "core/original.h"
#include "game/nis/nisactivity.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::anim {
}  // namespace nfs::anim



// FindScene, zSim.obj.

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

void* const kAnimPlayer = &::nfs::anim::WorldAnimationPlayer();

}  // namespace

// 0x006EA2F0, 39 bytes, slot 25 of the vtable at 0x008B0D60. thiscall, bare
// `ret`. Nought unless the object's slot +0x38 answers yes and a scene is
// named at +0x358; then the animation player finds it (0x0044A670).
void* NFS_THISCALL FindScene_6ea2f0(void* self) {
    // self is the subobject at +0x48; the object starts 0x48 below.
    auto* const activity = reinterpret_cast<::nfs::nis::NISActivity*>(
        static_cast<unsigned char*>(self) - 0x48);
    using ReadyFn = bool NFS_THISCALL(void*);
    using FindFn = void* NFS_THISCALL(void*, unsigned);
    if (!Slot<ReadyFn>(self, 0x38)(self)) {
        return nullptr;
    }
    const unsigned scene = activity->field_3a0;
    if (scene == 0) {
        return nullptr;
    }
    return ::nfs::CodeAt<FindFn>(0x0044a670u)(kAnimPlayer, scene);
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x006ea2f0, nfs::anim::FindScene_6ea2f0);
NFS_DIAGNOSTIC_CODE(0x006ea2f0, nfs::anim::FindScene_6ea2f0);
