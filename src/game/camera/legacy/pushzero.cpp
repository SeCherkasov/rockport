#include "game/array/wordvector.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// PushZero, zCamera.obj.

namespace nfs::camera {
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

// 0x00479540, 52 bytes. Appends a zero word to the vector {vtable, data
// +4, capacity +8, size +0xC}: when full, the capacity for size + 1 is
// asked of slot 0xC (thiscall, one word) and applied by 0x00478DB0
// (thiscall, `ret 0x4`); the new slot is written only when its address is
// not null. Thiscall, no stack words, bare `ret`.
using Grow479540Fn = unsigned NFS_THISCALL(void* self, unsigned wanted);

void NFS_THISCALL PushZero_479540(void* self) {
    const unsigned size = At<unsigned>(self, 0xcu);
    if (size >= At<unsigned>(self, 0x8u)) {
        const unsigned capacity =
            Slot<Grow479540Fn>(self, 0xcu)(self, size + 1);
        ::nfs::array::WordVecReserve(
            reinterpret_cast<::nfs::array::wordvecdetail::WordVec*>(self), capacity);
    }
    unsigned* const slot =
        At<unsigned*>(self, 0x4u) + At<unsigned>(self, 0xcu);
    if (slot != nullptr) {
        *slot = 0;
    }
    ++At<unsigned>(self, 0xcu);
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x00479540, nfs::camera::PushZero_479540);
NFS_DIAGNOSTIC_CODE(0x00479540, nfs::camera::PushZero_479540);
