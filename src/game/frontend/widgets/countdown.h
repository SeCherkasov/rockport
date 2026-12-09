#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// Observed Countdown prefix, not a claim about the allocation extent.
// The +0x30 listener is the receiver for Start/IsActive/RemainingValue.
// Fields and native boundaries: 59DD30, 5679B0, 567F10, 567F30, 567F40.
struct __attribute__((may_alias)) Countdown {
    Countdown* Initialize(void* owner, const char* packageName);
    void __attribute__((noipa, force_align_arg_pointer)) Start();
    bool __attribute__((noipa, force_align_arg_pointer)) IsActive() const;
    // The native ST0 result retains extended precision until its consumer.
    long double __attribute__((noipa, force_align_arg_pointer)) RemainingValue() const;
    void __attribute__((noipa, force_align_arg_pointer)) Update();

    static Countdown* NFS_THISCALL __attribute__((naked, noipa))
        InitializeStorage(Countdown*, void* owner, void* package, unsigned unread);
    static void NFS_THISCALL __attribute__((naked, noipa)) UpdateStorage(Countdown*, unsigned unread);
    static void NFS_THISCALL __attribute__((naked, noipa)) StartStorage(void* listener);
    static unsigned char NFS_THISCALL __attribute__((naked, noipa)) ActiveStorage(void* listener);
    static float NFS_THISCALL __attribute__((naked, noipa)) ValueStorage(void* listener);

private:
    Countdown* __attribute__((cdecl, noipa, force_align_arg_pointer)) InitializeBorrowed(const volatile unsigned*);
    void InitializeBaseAndListener(const char* package, const volatile unsigned& owner);
    void ResolveArt(const char* package);
    static Countdown* __attribute__((noipa, force_align_arg_pointer))
        InitializeBody(Countdown*, const volatile unsigned*);
    static void __attribute__((noipa, force_align_arg_pointer)) UpdateBody(Countdown*);
    static void __attribute__((noipa, force_align_arg_pointer)) StartBody(Countdown*);
    static unsigned __attribute__((noipa, force_align_arg_pointer)) ActiveBody(Countdown*);
    static long double __attribute__((noipa, force_align_arg_pointer)) ValueBody(Countdown*);

    bool HasArt() const;
    void UpdateSimulationTime();
    void UpdateWallTime();
    void ShowGo();
    void ShowDigit(unsigned script, const char* text);
    void Hide();
    void StepDown(int step);
    void SetTollArms(int raised);
    struct TollArm;
    static void ConstructTollArm(void*);
    static void __attribute__((noipa, force_align_arg_pointer,
                               optimize("no-omit-frame-pointer"))) ReleaseTollArm(void*);

public:
    unsigned table;
    unsigned char pad_4[0x4];
    void* ringNext;
    void* ringPrevious;
    const char* packageName;
    unsigned char pad_14[0x4];
    unsigned featureLow;
    unsigned featureHigh;
    unsigned field_20;
    unsigned field_24;
    unsigned char field_28;
    unsigned char pad_29[0x7];
    unsigned listenerTable;
    void* listenerOwner;
    void* artGroup;
    void* digitText;
    void* shadowText;
    int step;
    int startTick;
};

static_assert(offsetof(Countdown, table) == 0x0);
static_assert(offsetof(Countdown, ringNext) == 0x8);
static_assert(offsetof(Countdown, ringPrevious) == 0xc);
static_assert(offsetof(Countdown, packageName) == 0x10);
static_assert(offsetof(Countdown, featureLow) == 0x18);
static_assert(offsetof(Countdown, featureHigh) == 0x1c);
static_assert(offsetof(Countdown, field_20) == 0x20);
static_assert(offsetof(Countdown, field_24) == 0x24);
static_assert(offsetof(Countdown, field_28) == 0x28);
static_assert(offsetof(Countdown, listenerTable) == 0x30);
static_assert(offsetof(Countdown, listenerOwner) == 0x34);
static_assert(offsetof(Countdown, artGroup) == 0x38);
static_assert(offsetof(Countdown, digitText) == 0x3c);
static_assert(offsetof(Countdown, shadowText) == 0x40);
static_assert(offsetof(Countdown, step) == 0x44);
static_assert(offsetof(Countdown, startTick) == 0x48);

}  // namespace nfs::frontend
