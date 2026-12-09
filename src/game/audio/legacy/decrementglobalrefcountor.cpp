#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/sim/activity_interface.h"
#include "game/audio/original_data/objects.h"

// DecrementGlobalRefcountOrForward, zSpeech.obj.

namespace nfs::sweep03 {
// 0x007012c0: slot 9 of vtable_008B24A8, so `this` arrives in ecx, and the
// tail `jmp 0x6f6f00` hands it straight on -- 0x006F6F00 opens on
// `mov BYTE PTR [ecx+0x14],1` and never writes ecx first. Declaring either
// side without the convention loses the object.
void NFS_THISCALL DecrementGlobalRefcountOrForward(void* self) {
    unsigned* counter = reinterpret_cast<unsigned*>(NFS_AT_INT(bss_009922B4));
    if (*counter != 0) {
        --*counter;
        if (*counter == 0) {
            static_cast<sim::ActivityInterface*>(self)->Retire();
        }
    }
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x007012c0, nfs::sweep03::DecrementGlobalRefcountOrForward);
NFS_DIAGNOSTIC_CODE(0x007012c0, nfs::sweep03::DecrementGlobalRefcountOrForward);
