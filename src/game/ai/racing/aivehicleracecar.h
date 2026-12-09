#pragma once

#include <cstddef>
#include "game/ai/pursuit/aiperpvehicle.h"
#include "game/sim/registered_interface.h"

namespace nfs::ai {

// A racecar owns one registered IRacer link after its Perp vehicle base.
// IRacer methods enter with this at +0x7C4; scalar deletion supplies size0x7CC.
struct RacecarLifecycleEntry;
struct AIVehicleRacecar {
    // Cdecl factory borrows its true owner word until allocation completes.
    static void* Create(unsigned owner) __attribute__((naked, noipa));
    static AIVehicleRacecar* NFS_THISCALL Construct(AIVehicleRacecar*, void* owner);
    void Destroy();
    static void* NFS_THISCALL Delete(void* self, unsigned flags);
    // Retains the original elapsed-word cell across update callbacks.
    static void NFS_THISCALL Update(AIVehicleRacecar*, unsigned elapsedWord)
        __attribute__((naked, noipa));
    unsigned char ShouldUseSimplePhysics();
    void UpdatePhysicsMode();
    void UpdateCollisionProbe();
    void StepAttachment(unsigned elapsedWord);
    ::nfs::ai::AIPerpVehicle base;
    union { sim::RegisteredInterface racerInterface; unsigned char pad_7c4[8]; };

private:
    static void UpdateArgument(AIVehicleRacecar*, const volatile unsigned& elapsedWord)
        __attribute__((noipa, force_align_arg_pointer));
    struct Creation;
    static void* RunCreation(const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void BuildCreation(void*) __attribute__((noipa, force_align_arg_pointer));
    static void ReleaseCreation(void*) __attribute__((noipa, force_align_arg_pointer));
    friend struct RacecarLifecycleEntry;
    struct Lifetime;
    AIVehicleRacecar* Initialize(volatile unsigned& ownerWord);
    void RegisterRacer(Lifetime&, void* owner);
    void InstallRacecarTables();
    void AssignInitialGoal(volatile unsigned& ownerWord);
    static void BuildRacecar(void*);
    static void DestroyRacecar(void*);
    static void ReleaseRacer(void*);
    static void UnwindRacecar(void*);
};

static_assert(offsetof(AIVehicleRacecar, base) == 0);
static_assert(offsetof(AIVehicleRacecar, racerInterface) == 0x7c4);
static_assert(sizeof(AIVehicleRacecar) == 0x7cc);

}  // namespace nfs::ai
