#pragma once

#include "core/original.h"

#include <cstddef>
#include "game/ai/vehicles/aivehicle.h"

namespace nfs::ai {

// AIVehicleTraffic, as its constructor 0x0043B0D0 writes it: the AIVehicle
// (0x73C bytes) and the ITrafficAI part at +0x73C (its table and the owner's
// list). The size is the allocator operand of the factory.
struct AIVehicleTraffic {
    // Cdecl factory borrows its true owner word until allocation completes.
    static void* Create(unsigned owner) __attribute__((naked, noipa));
    // TC1 construction reuses true S4 as the goal-hash output home.
    static AIVehicleTraffic* Construct(AIVehicleTraffic*, void* params);
    static AIVehicleTraffic* NFS_THISCALL ConstructEntry(AIVehicleTraffic*, void* params);
    static AIVehicleTraffic* NFS_THISCALL Delete(AIVehicleTraffic* self, unsigned flags)
        __attribute__((naked, noipa));
    void* Destroy();
    static void* NFS_THISCALL DestroyEntry(AIVehicleTraffic*);
    ::nfs::ai::AIVehicle base;
    union { unsigned field_73c; unsigned trafficInterfaceTable; };
    union { void* field_740; void* trafficRegistry; };

private:
    struct Creation;
    static void* RunCreation(const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void BuildCreation(void*) __attribute__((noipa, force_align_arg_pointer));
    static void ReleaseCreation(void*) __attribute__((noipa, force_align_arg_pointer));
    struct ConstructionFrame;
    struct Construction;
    static AIVehicleTraffic* ConstructIncoming(AIVehicleTraffic*, ConstructionFrame*,
                                                unsigned phase, void* params);
    static void BuildConstruction(void*);
    static void UnwindConstruction(void*);
    static void ReleaseConstructionInterface(void*);
    struct Destruction;
    static void RunDestruction(void*);
    static void UnwindDestruction(void*);
    static AIVehicleTraffic* DeleteIncoming(AIVehicleTraffic*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};

static_assert(offsetof(AIVehicleTraffic, field_73c) == 0x73c);
static_assert(offsetof(AIVehicleTraffic, field_740) == 0x740);
static_assert(sizeof(AIVehicleTraffic) == 0x744);

}  // namespace nfs::ai
