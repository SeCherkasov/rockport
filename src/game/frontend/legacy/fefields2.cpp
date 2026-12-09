#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/widgets/dragtachometer.h"

// The vtable 0x008A2630 (its other slots are in frontend/fefields.cpp,
// msvc/adjust.cpp and msvc/fields.cpp): slot 3.

namespace nfs::frontend {
// 0x005A1260, 15 bytes. Slot 3: the first of three words is stored at
// +0x30 of the part (+0x60 of the object) only when it differs from what is
// there. Thiscall, `ret 0xc`.
void NFS_THISCALL Set_5a1260(void* self, unsigned value, unsigned,
                             unsigned) {
    // `self` is the part at +0x30: this body stands only in the table
    // 0x008A2630, which the constructor at 0x005A0EF0 plants at +0x30.
    auto* const tach = reinterpret_cast<DragTachometer*>(
        static_cast<unsigned char*>(self) - 0x30);
    if (static_cast<int>(value) != tach->field_60) {
        tach->field_60 = static_cast<int>(value);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a1260, nfs::frontend::Set_5a1260);
NFS_DIAGNOSTIC_CODE(0x005a1260, nfs::frontend::Set_5a1260);
