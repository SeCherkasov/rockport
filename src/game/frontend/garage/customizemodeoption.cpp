#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Customisation option widgets, unassigned_03.obj: the reaction slots of
// the two small tables 0x008B7588 and 0x008B7590 that Open_7AA730
// (0x007AA730) gives the widgets it appends. Each picks the mode word at
// 0x009B9E68 that the handler 0x007A2E20 switches on.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007AA6C0, 23 bytes. Slot 1 of 0x008B7588: on message 0x0C407210 (the
// second stack word) the mode at 0x009B9E68 becomes 0. The other four
// words are not read. Thiscall, `ret 0x14`.
void NFS_THISCALL PickMode0_7aa6c0(void*, unsigned, unsigned message,
                                   unsigned, unsigned, unsigned) {
    if (message == 0x0c407210u) {
        NFS_OBJ(bss_009B9E68) = 0u;
    }
}

// 0x007AA710, 23 bytes. Slot 1 of 0x008B7590: the same with mode 1.
// Thiscall, `ret 0x14`.
void NFS_THISCALL PickMode1_7aa710(void*, unsigned, unsigned message,
                                   unsigned, unsigned, unsigned) {
    if (message == 0x0c407210u) {
        NFS_OBJ(bss_009B9E68) = 1u;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007aa6c0, nfs::frontend::PickMode0_7aa6c0);
NFS_DIAGNOSTIC_CODE(0x007aa6c0, nfs::frontend::PickMode0_7aa6c0);
NFS_BIND_CODE(0x007aa710, nfs::frontend::PickMode1_7aa710);
NFS_DIAGNOSTIC_CODE(0x007aa710, nfs::frontend::PickMode1_7aa710);
