#include "game/world/streaming/carloader.h"
#include "core/hook.h"
#include "game/memory/allocation/car_evacuation_storage.h"

namespace nfs::memory { void HeapFree(void*); }

namespace nfs::world {

// 0x0073AA20: cdecl, no incoming words and no stack cleanup.
void CarLoader::ReleaseRetainedAllocations() {
    auto& retained = memory::CarEvacuationStorage::Shared();
    int count = retained.retainedCount;
    int index = 0;
    while (index < count) {
        memory::HeapFree(retained.ReadBuffer(static_cast<unsigned>(index)));
        // The release may change the ledger; reload before the next test.
        count = retained.retainedCount;
        ++index;
    }
    // Only normal completion forgets the count; there is no unwind reset.
    retained.retainedCount = 0;
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0073aa20, nfs::world::CarLoader::ReleaseRetainedAllocations);
NFS_DIAGNOSTIC_CODE(0x0073aa20, nfs::world::CarLoader::ReleaseRetainedAllocations);
