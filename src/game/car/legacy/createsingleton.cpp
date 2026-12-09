#include "game/anim/original_data/channel_tables.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "game/anim/resources/animation_library_allocators.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// CreateSingleton, zDynamics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0048D540, 47 bytes. Creates the four-byte object whose table is
// 0x00895568 through the allocator held in the function pointer at
// 0x008EE4D0 (cdecl, size then 0) and keeps it at both 0x009117F4 and
// 0x009117F0 (null on failure). Cdecl, bare `ret`, the object in eax.
using Create48d540AllocFn = void*(unsigned size, unsigned flags);

void* CreateSingleton_48d540() {
    void* const object = ::nfs::anim::ReadAnimationAllocator<Create48d540AllocFn>()(4, 0);
    if (object != nullptr) {
        At<unsigned>(object, 0x0) = ::nfs::anim::channel_tables::kChannelBank.Address();
        ::nfs::anim::PublishAnimationChannelManager(object);
        return object;
    }
    ::nfs::anim::PublishAnimationChannelManager(nullptr);
    return nullptr;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0048d540, nfs::car::CreateSingleton_48d540);
NFS_DIAGNOSTIC_CODE(0x0048d540, nfs::car::CreateSingleton_48d540);
