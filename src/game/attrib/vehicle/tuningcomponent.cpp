#include "game/frontend/legacy/feplayercardb.h"
#include "game/attrib/vehicle/junkman_tuning_readback.h"

#include "core/hook.h"
#include "game/attrib/instances/attrib.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
namespace {
typedef unsigned RawWord __attribute__((may_alias));

template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template<class T> T ReadAt(const void* address, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        static_cast<const unsigned char*>(address) + offset);
}
}  // namespace

struct JunkmanTuningReadback::ComponentQuery {
    frontend::CarCustomizeManager* manager;
    volatile RawWord* whichCell;
    CollectionHandle temporary;
    volatile float values[3];
    bool direct;
    bool volatile armed;
};

float NFS_THISCALL JunkmanTuningReadback::ReadComponent(
    frontend::CarCustomizeManager*, unsigned, unsigned char) {
    __asm__ volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                     "call %P0\n\tadd $8,%%esp\n\tret $8"
                     : : "i"(&JunkmanTuningReadback::ComponentArguments) : "memory");
}

float JunkmanTuningReadback::ComponentArguments(
    frontend::CarCustomizeManager* manager, volatile unsigned* arguments) {
    ComponentQuery query;
    const unsigned char direct =
        *reinterpret_cast<volatile unsigned char*>(arguments + 1);
    __asm__ volatile("" : : : "memory");
    query.manager = manager;
    query.whichCell = reinterpret_cast<volatile RawWord*>(arguments);
    query.direct = direct != 0u;
    query.armed = false;
    *reinterpret_cast<volatile RawWord*>(&query.values[0]) = 0u;
    *reinterpret_cast<volatile RawWord*>(&query.values[1]) = 0u;
    *reinterpret_cast<volatile RawWord*>(&query.values[2]) = 0u;
    platform::RunWithRuntimeCleanup(&ReadComponentTriple, &ReleaseComponentOnUnwind, &query);
    const unsigned which = *query.whichCell;
    if (which == 0u) return query.values[0];
    if (which == 1u) return query.values[1];
    if (which == 2u) return query.values[2];
    float zero;
    __asm__ volatile("flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) : "=t"(zero));
    return zero;
}

void JunkmanTuningReadback::ReadComponentTriple(void* payload) {
    auto& query = *static_cast<ComponentQuery*>(payload);
    if (query.direct) {
        Blend(reinterpret_cast<CollectionHandle*>(
                  reinterpret_cast<unsigned char*>(query.manager) + 8u),
              const_cast<float*>(query.values));
        return;
    }
    AskForCollection(query);
    Blend(&query.temporary, const_cast<float*>(query.values));
    query.armed = false;
    __asm__ volatile("" : : : "memory");
    HandleRelease(&query.temporary);
}

void JunkmanTuningReadback::AskForCollection(ComponentQuery& query) {
    const void* record = ReadAt<void*>(query.manager, 4u);
    const unsigned collectionKey = ReadAt<RawWord>(record, 8u);
    CollectionHandle::BindPhysicsVehicle(&query.temporary, collectionKey);

    void* const database = *reinterpret_cast<void* volatile*>(
        &NFS_OBJ(bss_0091CF90, .field_00));
    void* const profile = ReadAt<void*>(database, 0x10u);
    __asm__ volatile("" : : : "memory");
    record = ReadAt<void*>(query.manager, 4u);
    const unsigned key = ReadAt<RawWord>(record, 0u);
    __asm__ volatile("" : : : "memory");
    query.armed = true;
    reinterpret_cast<frontend::FEPlayerCarDB*>(static_cast<unsigned char*>(profile) + 0x414u)->
        ReadCustomization(key, &query.temporary);
}

void JunkmanTuningReadback::ReleaseComponentOnUnwind(void* payload) {
    auto& query = *static_cast<ComponentQuery*>(payload);
    if (!query.armed) return;
    query.armed = false;
    HandleRelease(&query.temporary);
}

// Preserve existing direct users' thiscall frame until their own migration.
float NFS_THISCALL __attribute__((naked)) JunkmanTuningComponent_7af220(
    void*, unsigned, unsigned char) {
    __asm__ volatile("jmp %P0" : : "i"(&JunkmanTuningReadback::ReadComponent));
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x007af220, nfs::attrib::JunkmanTuningReadback::ReadComponent);
NFS_DIAGNOSTIC_CODE(0x007af220, nfs::attrib::JunkmanTuningReadback::ReadComponent);
