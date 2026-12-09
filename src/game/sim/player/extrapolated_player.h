#pragma once

#include "game/sim/entity.h"
#include "game/sim/player/player_controls.h"

namespace nfs::sim {

struct InterfaceIndex;

// Descriptive owner name: the 68-byte factory adds a car import subscription
// to the established Entity prefix. The word at 5C is not initialized here.
struct __attribute__((may_alias)) ExtrapolatedPlayer {
    Entity entity;
    RegisteredInterface worldInterface;
    PlayerControls controls;
    unsigned unknown5c;
    void* volatile car;
    unsigned volatile worldTask;

    static ExtrapolatedPlayer* Initialize(void* storage);
    static void* Create(const volatile unsigned* arguments);
    void Destroy();
    // Native scalar deletion: by-value flags, full storage pointer result.
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    void AttachCar(const volatile unsigned& carWord);
    unsigned OnTask(const volatile unsigned* arguments);

private:
    struct Lifetime;
    struct Allocation;
    static void Construct(void* payload);
    static void Destruct(void* payload);
    static void ReleaseCredit(void* payload);
    static void ReleaseRemaining(void* payload);
    static void Allocate(void* payload);
    static void ReleaseAllocation(void* payload);
    void InstallTables();
    void EnrollInterfaces();
    static void AppendEnrollment(InterfaceIndex& index, unsigned word);
    static void AppendControlsEnrollment(InterfaceIndex& index, unsigned word);
    static unsigned GrowEnrollment(InterfaceIndex* index, unsigned count);

    static void InitializeWorldInterface(ExtrapolatedPlayer* player);
    static void InitializeControls(ExtrapolatedPlayer* player);
    static unsigned RegisterWorldTask(ExtrapolatedPlayer* player,
                                       volatile int* stage);
    static void ReleaseWorldInterface(ExtrapolatedPlayer* player,
                                       volatile int* stage);
    static ExtrapolatedPlayer* ConstructReserved(
        void* storage, const volatile unsigned* arguments);
    static unsigned ImportCar(ExtrapolatedPlayer* player,
                               const volatile unsigned* arguments);
};

static_assert(sizeof(ExtrapolatedPlayer) == 0x68);
static_assert(offsetof(ExtrapolatedPlayer, entity) == 0);
static_assert(offsetof(ExtrapolatedPlayer, worldInterface) == 0x4c);
static_assert(offsetof(ExtrapolatedPlayer, controls) == 0x54);
static_assert(offsetof(ExtrapolatedPlayer, unknown5c) == 0x5c);
static_assert(offsetof(ExtrapolatedPlayer, car) == 0x60);
static_assert(offsetof(ExtrapolatedPlayer, worldTask) == 0x64);

} // namespace nfs::sim
