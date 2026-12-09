#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// PushBack, zPhysics.obj.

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

// 0x00674000, 89 bytes. Appends one 24-byte record to the vector {+0x4
// data, +0x8 capacity, +0xC count}: when full, slot +0xC sizes count + 1
// and 0x00674060 (thiscall, `ret 0x4`) reserves it; the copy is skipped
// on a null slot address, the count grows anyway. thiscall, `ret 0x4`.
using PushBack674000GrowFn = unsigned NFS_THISCALL(void* self,
                                                  unsigned wanted);
using PushBack674000ReserveFn = void NFS_THISCALL(void* self,
                                                  unsigned capacity);

void NFS_THISCALL PushBack_674000(void* self, const unsigned* record) {
    const unsigned count = At<unsigned>(self, 0xc);
    if (count >= At<unsigned>(self, 0x8)) {
        const unsigned size =
            Slot<PushBack674000GrowFn>(self, 0xc)(self, count + 1);
        CodeAt<PushBack674000ReserveFn>(0x00674060u)(self, size);
    }
    unsigned* const slot =
        At<unsigned*>(self, 0x4) + At<unsigned>(self, 0xc) * 6;
    if (slot != nullptr) {
        slot[0] = record[0];
        slot[1] = record[1];
        slot[2] = record[2];
        slot[3] = record[3];
        slot[4] = record[4];
        slot[5] = record[5];
    }
    ++At<unsigned>(self, 0xc);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00674000, nfs::car::PushBack_674000);
NFS_DIAGNOSTIC_CODE(0x00674000, nfs::car::PushBack_674000);
