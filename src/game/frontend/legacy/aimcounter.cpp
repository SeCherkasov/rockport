#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/shiftupdater.h"

namespace nfs::frontend {

// 0x005A0DB0. A new target for the counter at +0x1C (+0x4C of the whole
// object). Reaching for a target it
// already stands on only publishes the reading; reaching for a different one
// records the direction of travel as plus or minus one and clears the progress.
void NFS_THISCALL AimCounter(void* self, int target, int rate, int reading,
                             bool timed) {
    // `this` is the subobject at +0x30 whose table 0x008A25B8 the
    // constructor 0x005A0C60 lays there; the fields are counted from the
    // start of the whole object.
    auto* const shift_updater = reinterpret_cast<ShiftUpdater*>(
        static_cast<char*>(self) - 0x30);
    if (target == shift_updater->field_4c) {
        shift_updater->field_50 = timed ? reading : 0;
        return;
    }
    const int direction = target > shift_updater->field_4c ? 1 : -1;
    shift_updater->field_4c = target;
    shift_updater->field_50 = 0;
    shift_updater->field_54 = direction;
    shift_updater->field_58 = timed ? rate : 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a0db0, nfs::frontend::AimCounter);
NFS_DIAGNOSTIC_CODE(0x005a0db0, nfs::frontend::AimCounter);
