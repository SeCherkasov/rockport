#include "game/frontend/widgets/icon_panel.h"
#include "game/frontend/map/marker_record_bank.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::leaf18 {
int NFS_THISCALL CountMatching_58ae50(void* self);
}  // namespace nfs::leaf18



// Two unreferenced leaves of unassigned_03.obj, the car-customize unit: the
// count of customize markers (the byte 0x009B9E8D and the count of
// 0x0058AE50 on 0x0091D928 are read together the same way by
// Refresh_7b1210 of the customize panel) and the lookup of the option in
// the cart. Placed with the customize screens of frontend.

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

}  // namespace

// 0x0058AE50 -- the count of matching entries of the table. Thiscall,
// `ret`.
using Count7a5730Fn = int NFS_THISCALL(void* self);

// 0x007A5730, 25 bytes. 1 when the byte at 0x009B9E8D is set, else the
// count 0x0058AE50 gives for the table at 0x0091D928 (a tail jump). Cdecl,
// no arguments, `ret`.
int MarkerCount_7a5730() {
    if (Global<unsigned char>(NFS_AT(bss_009B9E8D)) != 0) {
        return 1;
    }
    return ::nfs::Named<Count7a5730Fn>(&::nfs::leaf18::CountMatching_58ae50)(
        &::nfs::frontend::CareerMarkerRecords());
}

// 0x005870F0 -- the node at a 1-based position of the list, or null.
// Thiscall, one word, `ret 0x4`.

// 0x007A6470, 23 bytes. With a position at +0x1AC, the node of the list at
// +0x2C at that position (0x005870F0); null without one. Thiscall, `ret`.
void* NFS_THISCALL CartOption_7a6470(void* self) {
    const int index = At<int>(self, 0x1ac);
    if (index == 0) {
        return nullptr;
    }
    return reinterpret_cast<IconPanel*>(
        static_cast<unsigned char*>(self) + 0x2c)->OptionAt(index);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a5730, nfs::frontend::MarkerCount_7a5730);
NFS_DIAGNOSTIC_CODE(0x007a5730, nfs::frontend::MarkerCount_7a5730);
NFS_BIND_CODE(0x007a6470, nfs::frontend::CartOption_7a6470);
NFS_DIAGNOSTIC_CODE(0x007a6470, nfs::frontend::CartOption_7a6470);
