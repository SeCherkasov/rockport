#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/widgets/bustedmeter.h"

// BustedMeter, zFe2.obj.

namespace nfs::frontend {
// 0x005A02A0. The byte at +0x20 of the part at +0x30 (+0x50 of the object)
// taken, and the one behind it put down with it -- but only when what came
// in was nought and the second one was up.
void NFS_THISCALL BustedMeter_SetIsBusted(void* self, unsigned char value) {
    // `self` is the part at +0x30: this body stands only in the table
    // 0x008A248C, which the constructor at 0x005A01D0 plants at +0x30.
    auto* const bustedmeter = reinterpret_cast<BustedMeter*>(
        static_cast<unsigned char*>(self) - 0x30);
    bustedmeter->field_50 = value;
    if (value != 0u) {
        return;
    }
    if (bustedmeter->field_51 == 0u) {
        return;
    }
    bustedmeter->field_51 = 0u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a02a0, nfs::frontend::BustedMeter_SetIsBusted);
NFS_DIAGNOSTIC_CODE(0x005a02a0, nfs::frontend::BustedMeter_SetIsBusted);
