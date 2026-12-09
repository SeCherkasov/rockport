#include "core/hook.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Teardown of the zDynamics singleton kept at 0x009117F0.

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0048D570, 17 bytes. Deletes the singleton at 0x009117F0 (made by
// 0x0048D540) through slot 0 of its table with flags 1 (0x004A0680 for
// table 0x00895568, thiscall, ret 4); the global is left as it is. Dead in
// the retail build. cdecl, `ret`.
using Delete48d570Fn = void* NFS_THISCALL(void* self, int flags);

void DeleteSingleton_48d570() {
    void* const object = ::nfs::anim::OwnedAnimationChannelManager();
    if (object != nullptr) {
        Slot<Delete48d570Fn>(object, 0x0)(object, 1);
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0048d570, nfs::car::DeleteSingleton_48d570);
NFS_DIAGNOSTIC_CODE(0x0048d570, nfs::car::DeleteSingleton_48d570);
