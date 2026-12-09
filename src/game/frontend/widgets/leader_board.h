#pragma once
#if defined(__x86_64__)
#include "game/frontend/widgets/board_numeric.h"
#else

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// LeaderBoard, as its methods read it. Offsets are from the bodies at
// 0x0057AB10, 0x0058C160; the size is not known.
// Further offsets are from the body at 0x0059F0E0.
struct LeaderBoard {
    // Observed secondary registry prefix; not an allocation-size claim.
    struct __attribute__((may_alias)) ObserverPrefix { unsigned table; void* registry; };
    // Borrowed rows begin at +0x48 and have native stride 0x78. Unknown bytes
    // and mixed word/float representations remain explicit.
    struct __attribute__((may_alias)) RacerRow {
        char name[0x10];
        float progress;
        unsigned char unk_14[0x50];
        unsigned lapTimeBits;
        unsigned numberBits;
        float totalPoints;
        int lapsCompleted;
        unsigned char hasHeadset;
        unsigned char isBusted;
        unsigned char isKoed;
        unsigned char unk_77;
    };
    static LeaderBoard* InitializeAt(void* storage, void* registry, const char* screen);
    LeaderBoard* __attribute__((noipa, force_align_arg_pointer)) Initialize(volatile unsigned& registry, volatile unsigned& screen);
    void __attribute__((noipa, force_align_arg_pointer)) Destroy();
    LeaderBoard* __attribute__((noipa, force_align_arg_pointer)) Delete(const volatile unsigned& flags);
    void SetNumberOfRacers(unsigned value);
    void SetNumberOfLaps(unsigned value);
    void SetPlayerIndex(unsigned value);
    void SetRacerIsBusted(unsigned index, unsigned char value);
    void SetRacerIsKoed(unsigned index, unsigned char value);
    void SetRacerName(const volatile int& index, const char* const volatile& text);
    void SetRacerNumber(const volatile int& index, const volatile unsigned& value);
    void __attribute__((noipa, force_align_arg_pointer)) SetRacerTotalPoints(const volatile int& index, const volatile float& value);
    void SetRacerHasHeadset(const volatile int& index, const volatile unsigned char& value);
    void __attribute__((noipa, force_align_arg_pointer)) SetRacerProgress(const volatile int& index, const volatile float& value,
                          const volatile unsigned& bits);
    void __attribute__((cdecl, noipa, force_align_arg_pointer)) SetRacerLapsCompleted(const volatile int& index, const volatile int& lap,
                               const volatile unsigned& value, const volatile unsigned& screen);
    unsigned char __attribute__((cdecl, noipa, force_align_arg_pointer)) ShowLapTime(volatile unsigned& argument);

    // Primary native entries preserve their actual incoming subject word.
    void __attribute__((cdecl, noipa, force_align_arg_pointer)) Update(volatile unsigned& argument);
    unsigned char __attribute__((cdecl, noipa, force_align_arg_pointer)) ShowSplitTime(
        volatile unsigned& argument);

    static LeaderBoard* NFS_THISCALL __attribute__((naked, noipa))
        InitializeStorage(LeaderBoard*, void*, const char*, void*);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetNumberOfRacersStorage(ObserverPrefix*, unsigned);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetNumberOfLapsStorage(ObserverPrefix*, unsigned);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetPlayerIndexStorage(ObserverPrefix*, unsigned);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetRacerIsBustedStorage(ObserverPrefix*, unsigned, unsigned);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetRacerIsKoedStorage(ObserverPrefix*, unsigned, unsigned);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetRacerNameStorage(ObserverPrefix*, int, const char*);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetRacerNumberStorage(ObserverPrefix*, int, unsigned);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetRacerTotalPointsStorage(ObserverPrefix*, int, float);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetRacerHasHeadsetStorage(ObserverPrefix*, int, unsigned);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetRacerProgressStorage(ObserverPrefix*, int, float, unsigned, unsigned);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetRacerLapsCompletedStorage(ObserverPrefix*, int, int, unsigned, void*);
    static unsigned char NFS_THISCALL __attribute__((naked, noipa))
        ShowLapTimeStorage(LeaderBoard*, void*);
    static void NFS_THISCALL __attribute__((naked, noipa))
        UpdateStorage(LeaderBoard*, void*);
    static unsigned char NFS_THISCALL __attribute__((naked, noipa))
        ShowSplitTimeStorage(LeaderBoard*, void*);
    static LeaderBoard* NFS_THISCALL __attribute__((naked, noipa))
        DeleteObserverStorage(ObserverPrefix*, unsigned);
    static LeaderBoard* NFS_THISCALL __attribute__((naked, noipa))
        DeleteStorage(LeaderBoard*, unsigned);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        DestroyStorage(LeaderBoard*);

private:
    volatile RacerRow& RacerAt(unsigned index) const {
        return *reinterpret_cast<volatile RacerRow*>(reinterpret_cast<unsigned>(this) + 0x48u + index * 0x78u);
    }
    struct Construction;
    struct Destruction;
    void InitializePrefix(Construction& work);
    void BindRacerArt(Construction& work);
    void InitializeRacerRows();
    static void ConstructArt(void* payload);
    static void ReleaseConstructionStage(void* payload);
    static void UnwindConstruction(void* payload);
    static void DestroyArt(void* payload);
    static void UnwindDestruction(void* payload);

    void SelectArt(unsigned offset, unsigned key);
    void SelectArtUnlessMatching(unsigned offset, unsigned key);
    void __attribute__((cdecl, noipa)) AdvancePresentation();
    void UpdateRacerCaption(unsigned index);
    void UpdateRacerCaptions();
    void HideUnusedRacers();
    void UpdateBackingArt();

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
    unsigned char field_44;
    unsigned char pad_45[0x8b];
    float field_d0;
    unsigned char pad_d4[0x154];
    int field_228;
    unsigned char field_22c;
    unsigned char pad_22d[0x3];
    void* field_230;
};

static_assert(sizeof(LeaderBoard::ObserverPrefix) == 8);
static_assert(offsetof(LeaderBoard::ObserverPrefix, registry) == 4);
static_assert(offsetof(LeaderBoard, observer) == 0x30);
static_assert(sizeof(LeaderBoard::RacerRow) == 0x78);
static_assert(offsetof(LeaderBoard::RacerRow, progress) == 0x10);
static_assert(offsetof(LeaderBoard::RacerRow, lapTimeBits) == 0x64);
static_assert(offsetof(LeaderBoard::RacerRow, numberBits) == 0x68);
static_assert(offsetof(LeaderBoard::RacerRow, totalPoints) == 0x6c);
static_assert(offsetof(LeaderBoard::RacerRow, lapsCompleted) == 0x70);
static_assert(offsetof(LeaderBoard::RacerRow, hasHeadset) == 0x74);
static_assert(offsetof(LeaderBoard::RacerRow, isBusted) == 0x75);
static_assert(offsetof(LeaderBoard::RacerRow, isKoed) == 0x76);
static_assert(offsetof(LeaderBoard, field_0) == 0x0);
static_assert(offsetof(LeaderBoard, field_8) == 0x8);
static_assert(offsetof(LeaderBoard, field_c) == 0xc);
static_assert(offsetof(LeaderBoard, field_10) == 0x10);
static_assert(offsetof(LeaderBoard, field_18) == 0x18);
static_assert(offsetof(LeaderBoard, field_1c) == 0x1c);
static_assert(offsetof(LeaderBoard, field_20) == 0x20);
static_assert(offsetof(LeaderBoard, field_24) == 0x24);
static_assert(offsetof(LeaderBoard, field_28) == 0x28);
static_assert(offsetof(LeaderBoard, field_38) == 0x38);
static_assert(offsetof(LeaderBoard, field_3c) == 0x3c);
static_assert(offsetof(LeaderBoard, field_40) == 0x40);
static_assert(offsetof(LeaderBoard, field_44) == 0x44);
static_assert(offsetof(LeaderBoard, field_d0) == 0xd0);
static_assert(offsetof(LeaderBoard, field_228) == 0x228);
static_assert(offsetof(LeaderBoard, field_22c) == 0x22c);
static_assert(offsetof(LeaderBoard, field_230) == 0x230);

}  // namespace nfs::frontend

#endif
