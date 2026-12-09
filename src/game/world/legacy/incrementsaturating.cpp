#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/online/onlineracer.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// IncrementSaturatingCounter, zWorld.obj.

namespace nfs::sweep03 {

namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}  // namespace

// 0x00740fa0: bump a saturating 16-bit per-index counter at self+0x122c,
// gated by three global flags (the first is a byte read through a global
// pointer, not a fixed address -- global object base is the pointer's own
// operand, not the first `ds:` read).
void NFS_THISCALL IncrementSaturatingCounter(void* self, unsigned index) {
    void* obj = *reinterpret_cast<void**>(NFS_AT_INT(bss_0091CF90));
    unsigned char flag1 = At<unsigned char>(obj, 0x141);
    if (flag1 == 0 && *reinterpret_cast<unsigned*>(NFS_AT_INT(bss_00926064)) == 0) {
        return;
    }
    if (NFS_OBJ(onlineManagerStorage, .fixed_80.field_85) != 0) {
        return;
    }
    unsigned short& counter = ::nfs::frontend::OnlineRacerCounterUnchecked(self, index);
    if (counter >= 0xfe01u) {
        return;
    }
    counter = static_cast<unsigned short>(counter + 1);
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00740fa0, nfs::sweep03::IncrementSaturatingCounter);
NFS_DIAGNOSTIC_CODE(0x00740fa0, nfs::sweep03::IncrementSaturatingCounter);
