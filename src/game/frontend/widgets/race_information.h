#pragma once
#if defined(__x86_64__)
#include "game/frontend/widgets/hud_numeric.h"
#else

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// RaceInformation, counted from the start of the object. The constructor
// (0x0059EE10) puts the primary table 0x008A22F4 at +0x0 and the secondary
// table 0x008A22CC at +0x30. 0x0057A900 (slot 1 of 0x008A22F4) gets the
// start; the setters 0x0059EF80..0x0059F010 (slots 1..9 of 0x008A22CC) get
// this+0x30 and step back to it. The size is not known. A field is declared
// only where every body reads it as one type; the rest stay At<> (+0x48 and
// +0x50 are written as words by 0x0059EFD0 and 0x0059EFF0 and read as
// floats by 0x0057A900).
// Further offsets (+0x0, +0x8, +0xC, +0x10, +0x18, +0x1C, +0x20, +0x24,
// +0x28) are from the body at 0x0059EE10.
struct RaceInformation {
    // Registered secondary prefix observed at +0x30; not an allocation extent.
    struct __attribute__((may_alias)) ObserverPrefix {
        unsigned table;
        void* registry;
    };
    static RaceInformation* InitializeAt(void* storage, void* registry, const char* screen);
    RaceInformation* __attribute__((noipa, force_align_arg_pointer)) Initialize(volatile unsigned& registry, volatile unsigned& screen);
    void __attribute__((cdecl, noipa)) Update();
    void __attribute__((noipa, force_align_arg_pointer)) Destroy();
    RaceInformation* __attribute__((noipa, force_align_arg_pointer)) Delete(const volatile unsigned& flags);
    void SetNumberOfRacers(unsigned value);
    void SetNumberOfLaps(unsigned value);
    void SetPlayerPosition(unsigned value);
    void SetPlayerLapNumber(const volatile int& value);
    void SetPlayerLapTime(unsigned bits);
    void SetSuddenDeathMode(unsigned char value);
    void SetPlayerPercentComplete(unsigned bits);
    void SetPlayerTollboothsCrossed(unsigned value);
    void SetNumberOfTollbooths(unsigned value);

    static RaceInformation* NFS_THISCALL __attribute__((naked, noipa))
        InitializeStorage(RaceInformation*, void* registry, const char* screen, void* unread);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetNumberOfRacersStorage(ObserverPrefix*, unsigned);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetNumberOfLapsStorage(ObserverPrefix*, unsigned);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetPlayerPositionStorage(ObserverPrefix*, unsigned);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetPlayerLapNumberStorage(ObserverPrefix*, unsigned);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetPlayerLapTimeStorage(ObserverPrefix*, unsigned);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetSuddenDeathModeStorage(ObserverPrefix*, unsigned);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetPlayerPercentCompleteStorage(ObserverPrefix*, unsigned);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetPlayerTollboothsCrossedStorage(ObserverPrefix*, unsigned);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetNumberOfTollboothsStorage(ObserverPrefix*, unsigned);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        UpdateStorage(RaceInformation*, unsigned unread);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        DestroyStorage(RaceInformation*);
    static RaceInformation* NFS_THISCALL __attribute__((naked, noipa))
        DeleteStorage(RaceInformation*, unsigned flags);
    static RaceInformation* NFS_THISCALL __attribute__((naked, noipa))
        DeleteObserverStorage(ObserverPrefix*, unsigned flags);

private:
    struct Construction;
    struct Destruction;
    void InitializePrefix(Construction& work);
    void BindArt(Construction& work);
    static void ConstructArt(void* payload);
    static void ReleaseConstructionStage(void* payload);
    static void UnwindConstruction(void* payload);
    static void DestroyArt(void* payload);
    static void UnwindDestruction(void* payload);
    void SelectCaptionUnlessMatching(unsigned offset, unsigned key);
    void PrintCounter(unsigned valueOffset, unsigned labelOffset);

public:
    unsigned field_0;
    unsigned char pad_4[0x4];
    void* field_8;
    void* field_c;
    const char* field_10;
    unsigned char pad_14[0x4];
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned char field_28;
    unsigned char pad_29[7];
    ObserverPrefix observer;
    int field_38;
    int field_3c;
    int field_40;
    int field_44;
    unsigned char pad_48[0x4];
    unsigned char field_4c;
    unsigned char pad_4d[0x7];
    int field_54;
    int field_58;
    void* field_5c;
    void* field_60;
    void* field_64;
    void* field_68;
    void* field_6c;
    void* field_70;
    void* field_74;
    void* field_78;
    void* field_7c;
};

static_assert(sizeof(RaceInformation::ObserverPrefix) == 8);
static_assert(offsetof(RaceInformation::ObserverPrefix, registry) == 4);
static_assert(offsetof(RaceInformation, observer) == 0x30);
static_assert(offsetof(RaceInformation, field_0) == 0x0);
static_assert(offsetof(RaceInformation, field_8) == 0x8);
static_assert(offsetof(RaceInformation, field_c) == 0xc);
static_assert(offsetof(RaceInformation, field_10) == 0x10);
static_assert(offsetof(RaceInformation, field_18) == 0x18);
static_assert(offsetof(RaceInformation, field_1c) == 0x1c);
static_assert(offsetof(RaceInformation, field_20) == 0x20);
static_assert(offsetof(RaceInformation, field_24) == 0x24);
static_assert(offsetof(RaceInformation, field_28) == 0x28);
static_assert(offsetof(RaceInformation, field_38) == 0x38);
static_assert(offsetof(RaceInformation, field_3c) == 0x3c);
static_assert(offsetof(RaceInformation, field_40) == 0x40);
static_assert(offsetof(RaceInformation, field_44) == 0x44);
static_assert(offsetof(RaceInformation, field_4c) == 0x4c);
static_assert(offsetof(RaceInformation, field_54) == 0x54);
static_assert(offsetof(RaceInformation, field_58) == 0x58);
static_assert(offsetof(RaceInformation, field_5c) == 0x5c);
static_assert(offsetof(RaceInformation, field_60) == 0x60);
static_assert(offsetof(RaceInformation, field_64) == 0x64);
static_assert(offsetof(RaceInformation, field_68) == 0x68);
static_assert(offsetof(RaceInformation, field_6c) == 0x6c);
static_assert(offsetof(RaceInformation, field_70) == 0x70);
static_assert(offsetof(RaceInformation, field_74) == 0x74);
static_assert(offsetof(RaceInformation, field_78) == 0x78);
static_assert(offsetof(RaceInformation, field_7c) == 0x7c);

}  // namespace nfs::frontend

#endif
