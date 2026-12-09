#pragma once
#if defined(__x86_64__)
#include "game/frontend/widgets/board_numeric.h"
#else

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// MilestoneBoard, counted from the start of the object. The constructor
// (0x0059F440) puts the primary table 0x008A2420 at +0x0 and the secondary
// table 0x008A23F8 at +0x30. 0x0059F7C0 (slot 1 of 0x008A2420) gets the
// start; 0x0057AE30 (slot 8 of 0x008A23F8) gets this+0x30 and steps back to
// it. Secondary slot 7 is SetComplete (0x00568C40), slot 8 is SetCurrentValue.
// The rows (0x18 bytes each) start at +0x4C; progress/key/completion are at
// row+0xC/+0x4/+0x14. The size is not known.
// Further offsets (+0x0, +0xC, +0x10, +0x18, +0x1C, +0x20, +0x24, +0x28,
// +0x34, +0x39, +0x3C) are from the body at 0x0059F440.
struct MilestoneBoard {
    // Borrowed observed prefixes; neither declares the allocation extent.
    struct __attribute__((may_alias)) ObserverPrefix { unsigned table; void* registry; };
    struct __attribute__((may_alias)) MilestoneRow {
        unsigned iconHash;
        unsigned type;
        float goal;
        float currentValue;
        unsigned headerHash;
        unsigned char complete;
        unsigned char unk_15[3];
    };
    // The native constructor consumes three words; only registry and screen
    // are read. Its original screen cell later serves as the icon countdown.
    static MilestoneBoard* InitializeAt(void* storage, void* registry, const char* screen);
    MilestoneBoard* __attribute__((noipa, force_align_arg_pointer)) Initialize(
        void* volatile& registry, volatile unsigned& screen);
    void __attribute__((noipa, force_align_arg_pointer)) Destroy();
    MilestoneBoard* __attribute__((noipa, force_align_arg_pointer)) Delete(
        const volatile unsigned& flags);
    void SetInPursuit(unsigned char value);
    void SetChallengeSeries(unsigned char value);
    void SetNumberOfMilestones(unsigned value);
    void SetMilestoneIconHash(unsigned index, unsigned value);
    void SetMilestoneType(unsigned index, unsigned value);
    void __attribute__((noipa, force_align_arg_pointer)) SetMilestoneGoal(
        const volatile unsigned& index, const volatile float& value);
    void SetMilestoneHeaderHash(unsigned index, unsigned value);
    void __attribute__((cdecl, noipa, force_align_arg_pointer)) Update();
    int __attribute__((noipa, force_align_arg_pointer)) CountIncomplete() const;
    int __attribute__((noipa, force_align_arg_pointer)) CountComplete() const;
    int __attribute__((noipa, force_align_arg_pointer)) NextIncomplete() const;
    int __attribute__((noipa, force_align_arg_pointer)) FirstIncomplete() const;
    void __attribute__((noipa, force_align_arg_pointer)) SetComplete(int index, unsigned char value);
    // Original progress entry updates its incoming value cell when clamped.
    void __attribute__((noipa, force_align_arg_pointer)) SetCurrentValue(
        const int volatile& index, float volatile& value);

    static MilestoneBoard* NFS_THISCALL __attribute__((naked, noipa))
        InitializeStorage(MilestoneBoard*, void*, const char*, void*);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetInPursuitStorage(ObserverPrefix*, unsigned char);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetChallengeSeriesStorage(ObserverPrefix*, unsigned char);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetNumberOfMilestonesStorage(ObserverPrefix*, unsigned);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetMilestoneIconHashStorage(ObserverPrefix*, unsigned, unsigned);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetMilestoneTypeStorage(ObserverPrefix*, unsigned, unsigned);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetMilestoneGoalStorage(ObserverPrefix*, unsigned, float);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetMilestoneHeaderHashStorage(ObserverPrefix*, unsigned, unsigned);
    static MilestoneBoard* NFS_THISCALL __attribute__((naked, noipa))
        DeleteObserverStorage(ObserverPrefix*, unsigned);
    static MilestoneBoard* NFS_THISCALL __attribute__((naked, noipa))
        DeleteStorage(MilestoneBoard*, unsigned);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        DestroyStorage(MilestoneBoard*);
    static int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        CountIncompleteStorage(MilestoneBoard*);
    static int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        CountCompleteStorage(MilestoneBoard*);
    static int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        NextIncompleteStorage(MilestoneBoard*);
    static int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        FirstIncompleteStorage(MilestoneBoard*);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetCompleteStorage(ObserverPrefix*, int, unsigned char);
    static void NFS_THISCALL __attribute__((naked, noipa))
        SetCurrentValueStorage(ObserverPrefix*, int, float);
    static void NFS_THISCALL __attribute__((naked, noipa))
        UpdateStorage(MilestoneBoard*, unsigned);

private:
    ObserverPrefix& ObserverAt() const {
        return *reinterpret_cast<ObserverPrefix*>(reinterpret_cast<unsigned>(this) + 0x30u);
    }
    volatile MilestoneRow& MilestoneAt(unsigned index) const {
        return *reinterpret_cast<volatile MilestoneRow*>(reinterpret_cast<unsigned>(this) + 0x4cu + index * 0x18u);
    }
    struct Destruction;
    static void DestroyArt(void* payload);
    static void UnwindDestruction(void* payload);
    int CountPresentationRows(unsigned count, bool completed) const;
    void HideInactiveArt();
    void UpdateHeadings(int incomplete);
    void UpdateSelection(int incomplete);
    void UpdateBackingArt();
    void UpdateRowArt(void* scratch);
    void UpdateDescription(char* scratch);
    void SelectArt(unsigned offset, unsigned key);
    void SelectArtUnlessMatching(unsigned offset, unsigned key);
    void SelectArtWhenMatching(unsigned offset, unsigned asked, unsigned key);
    struct Construction;
    void InitializePrefix(Construction& work);
    void InitializeRows(Construction& work);
    void BindGroups();
    void BindIcons(Construction& work);
    void BindStatusArt();
    static void ConstructArt(void* payload);
    static void ReleaseConstructionStage(void* payload);
    static void UnwindConstruction(void* payload);
    unsigned char Completion(int index) const;
    int CountMatching(int count, bool completed) const;
    static void NormalizeValue(float volatile& value);
    void NotifyProgress(int index);

public:
    unsigned field_0;
    unsigned char pad_4[0x8];
    void* field_c;
    const char* field_10;
    unsigned char pad_14[0x4];
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned char field_28;
    unsigned char pad_29[0xb];
    void* field_34;
    unsigned char field_38;
    unsigned char field_39;
    unsigned char pad_3a[0x2];
    unsigned field_3c;
    int field_40;
    int field_44;
    int field_48;
    unsigned char pad_4c[0x60];
    void* field_ac;
    void* field_b0;
    void* field_b4;
    unsigned char pad_b8[0x20];
    void* field_d8;
    void* field_dc;
    void* field_e0;
};

static_assert(sizeof(MilestoneBoard::ObserverPrefix) == 8);
static_assert(offsetof(MilestoneBoard::ObserverPrefix, registry) == 4);
static_assert(sizeof(MilestoneBoard::MilestoneRow) == 0x18);
static_assert(offsetof(MilestoneBoard::MilestoneRow, type) == 4);
static_assert(offsetof(MilestoneBoard::MilestoneRow, goal) == 8);
static_assert(offsetof(MilestoneBoard::MilestoneRow, currentValue) == 0xc);
static_assert(offsetof(MilestoneBoard::MilestoneRow, headerHash) == 0x10);
static_assert(offsetof(MilestoneBoard::MilestoneRow, complete) == 0x14);
static_assert(offsetof(MilestoneBoard, field_0) == 0x0);
static_assert(offsetof(MilestoneBoard, field_c) == 0xc);
static_assert(offsetof(MilestoneBoard, field_10) == 0x10);
static_assert(offsetof(MilestoneBoard, field_18) == 0x18);
static_assert(offsetof(MilestoneBoard, field_1c) == 0x1c);
static_assert(offsetof(MilestoneBoard, field_20) == 0x20);
static_assert(offsetof(MilestoneBoard, field_24) == 0x24);
static_assert(offsetof(MilestoneBoard, field_28) == 0x28);
static_assert(offsetof(MilestoneBoard, field_34) == 0x34);
static_assert(offsetof(MilestoneBoard, field_38) == 0x38);
static_assert(offsetof(MilestoneBoard, field_39) == 0x39);
static_assert(offsetof(MilestoneBoard, field_3c) == 0x3c);
static_assert(offsetof(MilestoneBoard, field_40) == 0x40);
static_assert(offsetof(MilestoneBoard, field_44) == 0x44);
static_assert(offsetof(MilestoneBoard, field_48) == 0x48);
static_assert(offsetof(MilestoneBoard, field_ac) == 0xac);
static_assert(offsetof(MilestoneBoard, field_b0) == 0xb0);
static_assert(offsetof(MilestoneBoard, field_b4) == 0xb4);
static_assert(offsetof(MilestoneBoard, field_d8) == 0xd8);
static_assert(offsetof(MilestoneBoard, field_dc) == 0xdc);
static_assert(offsetof(MilestoneBoard, field_e0) == 0xe0);

}  // namespace nfs::frontend

#endif
