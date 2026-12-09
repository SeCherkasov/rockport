#include "game/ai/navigation/traffic_observer_registry.h"
#include "game/sim/object_index_storage.h"
#include "game/ai/navigation/traffic_population_internal.h"
#include "game/ai/original_data/objects.h"

#include "core/hook.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using namespace traffic_population;
using SampleTraffic = unsigned char NFS_THISCALL(void*, float*, unsigned*);
using VehiclePosition = const float* NFS_THISCALL(void*);

struct PopulationRange { unsigned cursor; unsigned end; };

PopulationRange BeginRange(unsigned firstCell, unsigned countCell) {
    // Both native initial loops load count before the first array pointer.
    const unsigned count = Raw(countCell);
    const unsigned first = Raw(firstCell);
    return {first, first + count * 4u};
}
unsigned EndRange(unsigned firstCell, unsigned countCell) {
    // Callback paths reload first before count, preserving a retained cursor.
    const unsigned first = Raw(firstCell);
    const unsigned count = Raw(countCell);
    return first + count * 4u;
}

bool IsWithinSpawnRadius(const float* candidate, const float* point,
                         unsigned radiusSquared) {
    unsigned short status;
    // 410A24..410A48 / 410A8F..410AB0: keep both wide differences,
    // square X then Z with peak four, and compare before discarding them.
    asm volatile("flds %[cz]\n\tfsubs %[pz]\n\tflds %[cx]\n\tfsubs %[px]\n\t"
                 "fld %%st(0)\n\tfmul %%st(1),%%st\n\tfld %%st(2)\n\t"
                 "fmul %%st(3),%%st\n\tfaddp\n\tfcomps %[radius]\n\t"
                 "fnstsw %%ax\n\tfstp %%st(0)\n\tfstp %%st(0)"
        : "=a"(status)
        : [cz] "m"(Raw(Address(candidate) + 8u)),
          [pz] "m"(Raw(Address(point) + 8u)),
          [cx] "m"(Raw(Address(candidate))), [px] "m"(Raw(Address(point))),
          [radius] "m"(Raw(radiusSquared))
        : "st", "st(1)", "st(2)", "st(3)", "memory");
    // JNP after TEST AH,5 selects odd parity: ordered less is occupied;
    // greater/equal and unordered continue to the next candidate.
    const unsigned condition = status & 0x0500u;
    return condition == 0x0100u || condition == 0x0400u;
}
}  // namespace

// The sampler borrows this filter and matrix across all traffic attempts.
// Preserve their native twelve-byte separation and the untouched middle word.
struct AITrafficManager::SpawnOccupancy {
    unsigned filter[2];
    unsigned unk_8;
    float matrix[16];
};

bool AITrafficManager::HasTrafficAtSpawnPoint(const float* point,
                                            SpawnOccupancy& sample) {
    using namespace traffic_population;
    auto range = BeginRange(TrafficObserverDataAddress(), TrafficObserverCountAddress());
    if (range.cursor == range.end) return false;
    do {
        void* const traffic = Pointer(Raw(range.cursor));
        if (Slot<SampleTraffic>(traffic, 0u)(traffic, sample.matrix,
                                            sample.filter) != 0u &&
            IsWithinSpawnRadius(sample.matrix + 12u, point,
                                NFS_AT(rdata_00890F90))) return true;
        range.cursor += 4u;
        range.end = EndRange(TrafficObserverDataAddress(), TrafficObserverCountAddress());
    } while (range.cursor != range.end);
    return false;
}

bool AITrafficManager::HasVehicleAtSpawnPoint(const float* point) {
    using namespace traffic_population;
    auto range = BeginRange(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(0u)), ::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(0u)));
    if (range.cursor == range.end) return false;
    do {
        void* const vehicle = Pointer(Raw(range.cursor));
        if (Slot<Flag>(vehicle, 0x88u)(vehicle) != 0u) {
            const float* const position = Slot<VehiclePosition>(vehicle, 0xcu)(vehicle);
            if (IsWithinSpawnRadius(position, point, NFS_AT(rdata_00890F8C)))
                return true;
        }
        range.cursor += 4u;
        range.end = EndRange(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(0u)), ::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(0u)));
    } while (range.cursor != range.end);
    return false;
}

unsigned char AITrafficManager::IsSpawnPointOccupiedArgument(
        [[maybe_unused]] AITrafficManager* self, volatile unsigned* actualPoint) {
    using namespace traffic_population;
    static_assert(offsetof(SpawnOccupancy, matrix) == 0xcu);
    static_assert(sizeof(SpawnOccupancy) == 0x4cu);
    // 4109C4 captures the pointer before HeightAtPoint borrows and overwrites
    // the true incoming argument cell. That cell remains live during callbacks.
    const float* const point = reinterpret_cast<const float*>(actualPoint[0]);
    SpawnOccupancy sample;
    Raw(Address(sample.filter)) = 0u;
    Raw(Address(sample.filter) + 4u) = 3u;
    if (world::WCollisionMgr::HeightAtPoint(point,
            reinterpret_cast<float*>(const_cast<unsigned*>(actualPoint)), nullptr) == 0u)
        return 1u;
    return HasTrafficAtSpawnPoint(point, sample) || HasVehicleAtSpawnPoint(point) ? 1u : 0u;
}

unsigned char NFS_THISCALL AITrafficManager::IsSpawnPointOccupied(
        AITrafficManager*, const float*) {
    // A short entry capture is necessary for the borrowed caller-owned word.
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&AITrafficManager::IsSpawnPointOccupiedArgument) : "memory");
}
}  // namespace nfs::ai

// The known 438076 client tests AL; physical upper-EAX/ECX/EDX/flags are
// unqualified outside that client. No complete incoming census is claimed.
NFS_BIND_CODE(0x004109c0, nfs::ai::AITrafficManager::IsSpawnPointOccupied);
NFS_DIAGNOSTIC_CODE(0x004109c0, nfs::ai::AITrafficManager::IsSpawnPointOccupied);
