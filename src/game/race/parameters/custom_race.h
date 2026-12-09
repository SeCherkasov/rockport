#pragma once

#include "game/race/parameters/race_parameters.h"
#include "core/original.h"

namespace nfs::race {

struct CustomRaceSettings;

struct __attribute__((may_alias)) CustomRace {
    RaceParameters params;
    void* activity;
    unsigned opponentCount;
    unsigned char reversed;
    unsigned char owned;
    unsigned char unk_1e[2];
    unsigned unk_20;

    CustomRace* Initialize(const RaceParameters* source);
    void Destroy();
    static CustomRace* NFS_THISCALL Delete(CustomRace*, unsigned)
        __attribute__((naked, noipa));
    static void* NFS_THISCALL CreateRaceActivity(CustomRace*)
        __attribute__((naked, noipa));
    void* ReadRoutePoint(unsigned index, unsigned* out) const;
    static void* NFS_THISCALL ReadRoutePointEntry(
        const CustomRace* race, unsigned index, unsigned* out)
        __attribute__((naked, noipa));
    unsigned ReadRouteHeading(unsigned index, unsigned* out) const;
    static unsigned NFS_THISCALL ReadRouteHeadingEntry(
        const CustomRace* race, unsigned index, unsigned* out)
        __attribute__((naked, noipa));
    void SetReversed(unsigned char value) { reversed = value; }
    void SetOpponentCount(unsigned value) { opponentCount = value; }
    static unsigned NFS_THISCALL SetLapCount(CustomRace* race, unsigned count);
    static unsigned NFS_THISCALL SetKnockoutsPerLap(
        CustomRace* race, unsigned char enabled, unsigned count);
    static unsigned NFS_THISCALL SetCatchUpEnabled(CustomRace* race, unsigned enabled);
    static unsigned NFS_THISCALL SetCopsEnabled(CustomRace* race, unsigned enabled);
    static unsigned NFS_THISCALL SetTrafficDensity(CustomRace* race, int density);
    static unsigned NFS_THISCALL SetDifficulty(CustomRace* race, int level);
    static unsigned NFS_THISCALL SetWordAttribute(
        CustomRace* race, unsigned key, const unsigned* value, int index);
    static unsigned NFS_THISCALL SetByteAttribute(
        CustomRace* race, unsigned key, const unsigned char* value, int index);

    // Applies the observed saved-settings prefix; no ownership is transferred.
    static void NFS_STDCALL __attribute__((noipa, force_align_arg_pointer))
        ApplySavedSettings(CustomRace* race, const volatile CustomRaceSettings* settings);

private:
    struct ActivityCreationFrame;
    static void* __attribute__((noipa, force_align_arg_pointer))
        CreateRaceActivityBorrowed(CustomRace*, ActivityCreationFrame*);
    static void* __attribute__((noipa, force_align_arg_pointer))
        ReadRoutePointBorrowed(const CustomRace*, const RoutePointArguments*);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        ReadRouteHeadingBorrowed(const CustomRace*, RoutePointArguments*);
    struct AttributeArguments;
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        StoreAttribute(CustomRace*, const volatile AttributeArguments*, bool byte);
    static void ApplyCatchUpAndCops(CustomRace*, const volatile CustomRaceSettings*);
    static void ApplyRaceConditions(CustomRace*, const volatile CustomRaceSettings*);
    static void ApplyTrafficAndDirection(CustomRace*, const volatile CustomRaceSettings*);
};
static_assert(offsetof(CustomRace, params) == 0);
static_assert(offsetof(CustomRace, activity) == 0x14);
static_assert(offsetof(CustomRace, opponentCount) == 0x18);
static_assert(offsetof(CustomRace, reversed) == 0x1c);
static_assert(offsetof(CustomRace, owned) == 0x1d);
static_assert(offsetof(CustomRace, unk_20) == 0x20);
static_assert(sizeof(CustomRace) == 0x24);

}  // namespace nfs::race
