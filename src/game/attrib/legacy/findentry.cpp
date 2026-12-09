#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/vehicle/junkman_slot_table.h"

namespace nfs::attrib {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0066B850. Walk the 0x1C-strided table at 0x008F87A0 for the key, and stop
// when the word 0x24 past the current entry is zero. The guard reads that word
// before the step, so the entry it belongs to is the one just examined; that
// is the original's own indexing.
void* FindEntry_66b850(unsigned key) {
    if (Global<unsigned>(JunkmanFirstPresenceAddress()) == 0u) {
        return nullptr;
    }
    unsigned char* entry = reinterpret_cast<unsigned char*>(JunkmanSlotTableAddress());
    for (;;) {
        if (*reinterpret_cast<unsigned*>(entry) == key) {
            return entry;
        }
        const unsigned next = *reinterpret_cast<unsigned*>(entry + 0x24);
        entry += 0x1c;
        if (next == 0u) {
            return nullptr;
        }
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0066b850, nfs::attrib::FindEntry_66b850);
NFS_DIAGNOSTIC_CODE(0x0066b850, nfs::attrib::FindEntry_66b850);
