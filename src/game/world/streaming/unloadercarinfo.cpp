#include "game/car/original_data/car_resource_slots.h"
#include "game/world/vehicles/vehicle_chunk_publication.h"
#include "core/field.h"
#include "game/car/parts/carpart.h"
#include "game/car/parts/carparttable.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/file/legacy/file.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

// UnloaderCarInfo, zWorld.obj.

namespace nfs::sweep19 {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00747990. A message handler, slot 38 of vtable 0x008F7DD8. 0x00034600
// drops the global at 0x009B09D8; 0x80034602 unlinks the message from its own
// ring and takes it back off the three running totals at 0x009B26B0. Anything
// else is not ours.
int UnloaderCarInfo(void* message) {
    const unsigned id = At<unsigned>(message, 0x0);
    if (id == 0x00034600u) {
        ::nfs::world::VehicleModelRecords() = nullptr;
        return 1;
    }
    if (id == 0x80034602u) {
        auto* const table = reinterpret_cast<::nfs::car::CarPartTablePrefix*>(
            static_cast<unsigned char*>(message) + 0x10);
        void* const next = table->next;
        void* const prev = table->previous;
        At<void*>(prev, 0x0) = next;
        At<void*>(next, 0x4) = prev;
        --NFS_OBJ(carPartTableCatalog, .table_count);
        NFS_OBJ(carPartTableCatalog, .part_count) -= table->part_count;
        NFS_OBJ(carPartTableCatalog, .payload_bytes) -= At<unsigned>(message, 0x4);
        return 1;
    }
    return 0;
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x00747990, nfs::sweep19::UnloaderCarInfo);
NFS_DIAGNOSTIC_CODE(0x00747990, nfs::sweep19::UnloaderCarInfo);
