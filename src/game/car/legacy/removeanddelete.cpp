#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



// RemoveAndDelete, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0067DCE0, 91 bytes. Removes an object from the pooled list whose head
// is +0x4: no entry whose +0x8 is the object answers false. The entry is
// unlinked, its 12 bytes go back to gFastMem (0x005D0370) and the count
// +0x8 drops; then the object, when not null, is deleted through its slot
// 0 with 1, and the answer is true. Thiscall, `ret 0x4`, answer in al.
using Remove67dce0DeleteFn = void NFS_THISCALL(void* self, int flags);

bool NFS_THISCALL RemoveAndDelete_67dce0(void* self, void* object) {
    void* const head = At<void*>(self, 0x4);
    void* entry = At<void*>(head, 0x0);
    for (;;) {
        if (entry == head) {
            return false;
        }
        if (At<void*>(entry, 0x8) == object) {
            break;
        }
        entry = At<void*>(entry, 0x0);
    }
    if (entry != head) {
        At<void*>(At<void*>(entry, 0x4), 0x0) = At<void*>(entry, 0x0);
        At<void*>(At<void*>(entry, 0x0), 0x4) = At<void*>(entry, 0x4);
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, entry, 0xcu, nullptr);
        --At<int>(self, 0x8);
    }
    if (object != nullptr) {
        Slot<Remove67dce0DeleteFn>(object, 0x0)(object, 1);
    }
    return true;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067dce0, nfs::car::RemoveAndDelete_67dce0);
NFS_DIAGNOSTIC_CODE(0x0067dce0, nfs::car::RemoveAndDelete_67dce0);
