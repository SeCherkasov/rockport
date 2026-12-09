#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::init {

// EPlayRaceNIS's proved 24h-byte prefix. Arena charges and allocations are
// caller policies: the constructor publishes a 30h charge, not a sizeof claim.
struct __attribute__((may_alias)) RaceNISEvent {
    volatile unsigned vtable;
    volatile unsigned charge;
    void* volatile marker;
    const char* volatile scene;
    const char* volatile sceneType;
    volatile unsigned player;
    volatile unsigned track;
    const char* volatile preMovie;
    const char* volatile postMovie;

    RaceNISEvent* Construct(void*, const char*, const char*, unsigned, unsigned,
                            const char*, const char*);
    static RaceNISEvent* NFS_THISCALL ConstructEntry(RaceNISEvent*, void*,
        const char*, const char*, unsigned, unsigned, const char*, const char*)
        __attribute__((naked, noipa));
    static RaceNISEvent* Make(void* payload);
    static RaceNISEvent* MakeEntry(void*) __attribute__((naked, noipa));

private:
    struct Frame;
    struct Construction;
    struct Making;
    static RaceNISEvent* ConstructIncoming(RaceNISEvent*, Frame*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void RunConstruction(void*);
    static void UnwindConstruction(void*);
    static void CopyEventData(Construction&);
    static void Launch(Construction&);
    static bool SelectSceneKind(Construction&);
    static bool MomentAllowed(Construction&);
    static bool NearbyMoment(Construction&, void*);
    static void AttachPlayerCars(Construction&, void*);
    static void SetStartAndMovies(Construction&, void*);
    static RaceNISEvent* MakeIncoming(volatile unsigned*, void* const volatile*)
        __attribute__((noipa, force_align_arg_pointer));
    static void RunMake(void*);
    static void UnwindMake(void*);
};
static_assert(sizeof(RaceNISEvent) == 0x24);
static_assert(offsetof(RaceNISEvent, marker) == 8);
static_assert(offsetof(RaceNISEvent, scene) == 0xc);
static_assert(offsetof(RaceNISEvent, sceneType) == 0x10);
static_assert(offsetof(RaceNISEvent, player) == 0x14);
static_assert(offsetof(RaceNISEvent, track) == 0x18);
static_assert(offsetof(RaceNISEvent, preMovie) == 0x1c);
static_assert(offsetof(RaceNISEvent, postMovie) == 0x20);
}
