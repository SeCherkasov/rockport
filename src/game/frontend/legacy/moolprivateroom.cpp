#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/mo_ol_privateroom.h"
#include "core/original_data/shared/objects.h"

// MO_OL_PrivateRoom, unassigned_03.obj.

namespace nfs::frontend {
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
using Toggle7abd00KeyFn = void NFS_THISCALL(void* self, unsigned key);
using Toggle7abd00PlainFn = void NFS_THISCALL(void* self);

// 0x007AB950, 90 bytes, slot 1 of 0x008B75E0. On the keys 0x9120409E and
// 0xB5971BF1 flips the byte +0x173 of [0x0091CF90] (`sete`); whenever that
// byte is then set, +0x144 is cleared. Raises +0x2A, calls slot +0x38
// with the key (`ret 0x4`) and slot +0xC. Thiscall, `ret 0x8`: the key is
// the second word (`mov ecx,[esp+0xc]` after one push), the first unused.
void NFS_THISCALL TogglePrivate_7ab950(void* self, unsigned /*unused*/,
                                       unsigned key) {
    auto* const mo_ol_private_room = static_cast<::nfs::frontend::MO_OL_PrivateRoom*>(self);
    if (key == 0x9120409eu || key == 0xb5971bf1u) {
        void* const settings = NFS_OBJ(bss_0091CF90, .field_00);
        At<unsigned char>(settings, 0x173) =
            At<unsigned char>(settings, 0x173) == 0 ? 1 : 0;
    }
    void* const settings = NFS_OBJ(bss_0091CF90, .field_00);
    if (At<unsigned char>(settings, 0x173) != 0) {
        At<unsigned char>(settings, 0x144) = 0;
    }
    mo_ol_private_room->field_2a = 1;
    (*Slot<Toggle7abd00KeyFn>(self, 0x38))(self, key);
    (*Slot<Toggle7abd00PlainFn>(self, 0xc))(self);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007ab950, nfs::frontend::TogglePrivate_7ab950);
NFS_DIAGNOSTIC_CODE(0x007ab950, nfs::frontend::TogglePrivate_7ab950);
