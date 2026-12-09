#include "game/frontend/original_data/frontend_preset_car_ring.h"
#include "core/field.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// UnloaderFEPresetCars, zWorld.obj.

namespace nfs::sweep03 {

namespace {
containers::RingLinks* FrontendPresetCarsRing() {
    return reinterpret_cast<containers::RingLinks*>(NFS_AT(frontendPresetCarRing));
}
void ReleaseFrontendPresetCars() {
    auto* const ring = FrontendPresetCarsRing();
    // Preset car records are embedded in the loaded chunk.
    while (ring->next != ring) {
        auto* const node = static_cast<containers::RingLinks*>(ring->next);
        node->Unlink();
        containers::RingLinks::InitializeSentinel(node);
    }
}
int InitializeFrontendPresetCars() {
    containers::RingLinks::InitializeSentinel(FrontendPresetCarsRing());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseFrontendPresetCars);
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
// 0x007480e0: drains a second sentinel-based structure rooted at 0x9b2bf4,
// unlinking node after node until it reads back its own address. Transcribed
// literally: nothing in 0x00748090 initializes that slot, so its meaning
// belongs to code outside this sweep.
bool UnloaderFEPresetCars(void* descriptor) {
    if (At<unsigned>(descriptor, 0) != 0x30220u) {
        return false;
    }
    for (;;) {
        void* node = *reinterpret_cast<void**>(NFS_AT_INT(frontendPresetCarRing));
        if (node == reinterpret_cast<void*>(NFS_AT_INT(frontendPresetCarRing))) {
            break;
        }
        void* prev = At<void*>(node, 0);
        void* next = At<void*>(node, 4);
        At<void*>(next, 0) = prev;
        At<void*>(prev, 4) = next;
    }
    return true;
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x007480e0, nfs::sweep03::UnloaderFEPresetCars);
NFS_DIAGNOSTIC_CODE(0x007480e0, nfs::sweep03::UnloaderFEPresetCars);

NFS_BIND_CODE(0x0088b940, nfs::sweep03::InitializeFrontendPresetCars);
NFS_DIAGNOSTIC_CODE(0x0088b940, nfs::sweep03::InitializeFrontendPresetCars);
