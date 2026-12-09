#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "core/field.h"
#include "game/anim/legacy/canimworldscene.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/legacy/class_008938dc.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/pools/objpool.h"

namespace nfs::memory {
int bCountFreeSlots(const void* self);;
using bCountFreeSlotsFn = int(const void* self);;
}  // namespace nfs::memory
// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::anim {
}  // namespace nfs::anim
namespace nfs::audio {
void NFS_THISCALL Destroy_4a9250(void* self);
void* NFS_THISCALL Construct_4a91a0(void* self, unsigned name, unsigned kind, unsigned third);
}  // namespace nfs::audio
// Allocate, Create, Delete, Destroy and others, zAnim.obj.

namespace nfs::anim {
// 0x008EE4D0 holds the allocator entry point: cdecl (size, flags).
using Allocate446de0Fn = void*(unsigned size, unsigned flags);
// 0x004A91A0: constructor, thiscall, `ret 0xc` (name, kind, third);
// answers self.
using Construct446de0Fn = void* NFS_THISCALL(void* self, unsigned name,
                                             unsigned kind, unsigned third);

// 0x00446DE0, 40 bytes. Allocates 0x30 bytes through the allocator stored
// at 0x008EE4D0 (flags 0) and constructs it with (name, kind, 0) through
// 0x004A91A0, answering what that answers; null when allocation fails.
// Cdecl, three words, bare `ret`: after `add esp,0x8` the original reads
// [esp+0x8] and [esp+0xc] (0x00446DF5, 0x00446DF1), the second and third
// words; the first is never read.
void* Create_446de0(unsigned /*unused*/, unsigned name, unsigned kind) {
    void* const block =
        (::nfs::anim::ReadAnimationAllocator<Allocate446de0Fn>())(0x30u, 0u);
    if (block == nullptr) {
        return nullptr;
    }
    return ::nfs::Named<Construct446de0Fn>(&::nfs::audio::Construct_4a91a0)(block, name, kind,
                                                         0u);
}

}  // namespace nfs::anim

namespace nfs::anim {
// 0x004A9250, EAGL4::DynamicLoader::~DynamicLoader: thiscall, bare `ret`.
using Destruct446e10Fn = void NFS_THISCALL(void* self);
// The free routine stored at 0x008EE4D4: cdecl (block, size).
using Free446e10Fn = void(void* block, unsigned size);

// 0x00446E10, 33 bytes. Scalar deleting destructor: runs the loader's
// destructor and, with bit 0 of `flags`, frees the 0x30-byte object
// through the routine at 0x008EE4D4. Answers `self`. Thiscall, `ret 0x4`.
void* NFS_THISCALL Destroy_446e10(void* self, unsigned char flags) {
    ::nfs::Named<Destruct446e10Fn>(&::nfs::audio::Destroy_4a9250)(self);
    if ((flags & 1u) != 0) {
        (::nfs::anim::ReadAnimationReleaser<Free446e10Fn>())(self, 0x30u);
    }
    return self;
}

}  // namespace nfs::anim

namespace nfs::anim {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using AllocFn_446e40 = void*(unsigned size, unsigned flags);

}  // namespace

// 0x00446E40, 20 bytes. Allocates 64 bytes per element of the second word
// through the hook held at 0x008EE4D0 (cdecl: size, zero); the first word
// is never read. Cdecl, `ret`.
void* Allocate_446e40(unsigned /*unused*/, unsigned count) {
    return ::nfs::anim::ReadAnimationAllocator<AllocFn_446e40>()(count << 6, 0u);
}

}  // namespace nfs::anim

namespace nfs::anim {

}  // namespace nfs::anim

namespace nfs::anim {
namespace {using ThisFn_44a3a0 = void NFS_THISCALL(void* self);
using FreeFn_44a3a0 = void(void* block, unsigned size);

}  // namespace

// 0x0044A3A0, 30 bytes. Deleting destructor: with a loader, tears it down
// (0x004A9250) and returns its 0x30 bytes through the hook held at
// 0x008EE4D4. Cdecl, `ret`.
void Delete_44a3a0(void* loader) {
    if (loader != nullptr) {
        ::nfs::Named<ThisFn_44a3a0>(&::nfs::audio::Destroy_4a9250)(loader);
        ::nfs::anim::ReadAnimationReleaser<FreeFn_44a3a0>()(loader, 0x30u);
    }
}

}  // namespace nfs::anim

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


}  // namespace nfs::anim

namespace nfs::anim {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// Slot +0x30 of the object stored at 0x009117F4: thiscall, one word.
using Release48e3e0Fn = void NFS_THISCALL(void* self, void* entry);

// 0x0048E3E0, 40 bytes. Hands each of the [+0x4] entries of the array at
// +0x10, last first (signed count, `dec; js`), to slot +0x30 of the object
// stored at 0x009117F4 -- object, table and array re-read every step.
// Cdecl (set), bare `ret`.
void ReleaseAll_48e3e0(void* set) {
    for (int index = At<int>(set, 0x4u) - 1; index >= 0; --index) {
        void* const entry = At<void**>(set, 0x10u)[index];
        void* const owner = ::nfs::anim::CurrentAnimationChannelManager();
        Slot<Release48e3e0Fn>(owner, 0x30u)(owner, entry);
    }
}

}  // namespace nfs::anim

namespace nfs::anim {

}  // namespace nfs::anim

NFS_BIND_CODE(0x00446de0, nfs::anim::Create_446de0);
NFS_DIAGNOSTIC_CODE(0x00446de0, nfs::anim::Create_446de0);
NFS_BIND_CODE(0x00446e10, nfs::anim::Destroy_446e10);
NFS_DIAGNOSTIC_CODE(0x00446e10, nfs::anim::Destroy_446e10);
NFS_BIND_CODE(0x00446e40, nfs::anim::Allocate_446e40);
NFS_DIAGNOSTIC_CODE(0x00446e40, nfs::anim::Allocate_446e40);
NFS_BIND_CODE(0x0044a3a0, nfs::anim::Delete_44a3a0);
NFS_DIAGNOSTIC_CODE(0x0044a3a0, nfs::anim::Delete_44a3a0);
NFS_BIND_CODE(0x0048e3e0, nfs::anim::ReleaseAll_48e3e0);
NFS_DIAGNOSTIC_CODE(0x0048e3e0, nfs::anim::ReleaseAll_48e3e0);
