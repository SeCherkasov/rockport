#include "game/ai/racing/vehicle_nos_potential.h"
#include "game/ai/racing/potential_numeric_leaves.h"
#include "core/hook.h"
#include "game/attrib/collections/collection_handle.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::attrib {
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
void* DefaultValuePtr(unsigned);
}

namespace nfs::ai {
namespace {
using ReadCollection = void* NFS_THISCALL(void*);
using ReadStep = void* NFS_THISCALL(void*);
struct __attribute__((may_alias)) VehicleTable {
    void* unk_00[18];
    ReadCollection* volatile collection;
    void* unk_4c[32];
    ReadStep* volatile step;
};
struct __attribute__((may_alias)) Vehicle { VehicleTable* volatile table; };
static_assert(offsetof(VehicleTable, collection) == 0x48);
static_assert(offsetof(VehicleTable, step) == 0xcc);
static_assert(offsetof(VehicleNosPotentialResult, maximum) == 4);

// This existing class-specific binder retains its 0x20-byte default record.
using OpenHandle = void NFS_THISCALL(attrib::CollectionHandle*, const void*, unsigned, void*);
// Both providers return a wide x87 value, without an intervening F32 store.
using ReadEdge = long double(attrib::CollectionHandle*, void*);

struct QueryState {
    VehicleNosPotentialResult* output;
    Vehicle* vehicle;
    attrib::CollectionHandle handle;
    volatile bool armed;
};

__attribute__((always_inline)) inline void StoreMinimum(
    volatile float& destination, long double value) {
    const auto& one = *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
    const auto& zero = *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
    // Equal, below and unordered replace the wide answer with a fresh zero.
    asm volatile("fsubs %[one]\n\tfcoms %[zero]\n\tfnstsw %%ax\n\t"
                 "testb $0x41,%%ah\n\tje 1f\n\tfstp %%st(0)\n\t"
                 "flds %[zero]\n\t1: fstps %[destination]"
                 : [destination] "=m"(destination)
                 : "t"(value), [one] "m"(one), [zero] "m"(zero)
                 : "eax", "cc", "st", "memory");
}
__attribute__((always_inline)) inline void StoreMaximum(
    volatile float& destination, long double value) {
    asm volatile("fstps %[destination]" : [destination] "=m"(destination)
                 : "t"(value) : "st", "memory");
}

void ReadPotential(void* payload) {
    auto& state = *static_cast<QueryState*>(payload);
    Vehicle* const vehicle = state.vehicle;
    void* const collection = vehicle->table->collection(vehicle);
    const void* value = attrib::GetValuePtr(collection, 0xb1669f64u, 0);
    if (value == nullptr) value = attrib::DefaultValuePtr(0xc);
    CodeAt<OpenHandle>(0x00407630u)(&state.handle, value, 0, nullptr);

    // 407821 fetches this table before state 0 is armed at 407825.
    VehicleTable* const firstTable = vehicle->table;
    state.armed = true;
    void* step = firstTable->step(vehicle);
    StoreMinimum(state.output->minimum, PotentialNosFirst(reinterpret_cast<const void*>(state.handle.base), step));
    // The callback can replace the table and can observe the preceding store.
    step = vehicle->table->step(vehicle);
    StoreMaximum(state.output->maximum, PotentialNosSecond(reinterpret_cast<const void*>(state.handle.base), step));
}

void ReleasePotential(void* payload) {
    auto& state = *static_cast<QueryState*>(payload);
    if (state.armed) {
        // 40787D disarms before the release, including an unwind in release.
        state.armed = false;
        state.handle.Release();
    }
}
}  // namespace

VehicleNosPotentialResult* VehicleNosPotential::Query(
    VehicleNosPotentialResult* output, void* vehicle) {
    QueryState state;
    state.output = output;
    state.vehicle = static_cast<Vehicle*>(vehicle);
    state.armed = false;
    platform::RunWithRuntimeCleanup(&ReadPotential, &ReleasePotential, &state);
    return output;
}

VehicleNosPotentialResult* NFS_THISCALL VehicleNosPotential::QueryNative(
    VehicleNosPotentialResult* output, void* vehicle) {
    return Query(output, vehicle);
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x004077d0, nfs::ai::VehicleNosPotential::QueryNative);
NFS_DIAGNOSTIC_CODE(0x004077d0, nfs::ai::VehicleNosPotential::QueryNative);
