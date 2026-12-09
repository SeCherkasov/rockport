#pragma once

#include <cstddef>
#include <cstdint>
#include "core/original.h"
#include "game/frontend/garage/selectable_part_record.h"

namespace nfs::frontend {
namespace customization_cart {
struct PendingPartCarrier;
}

// CarCustomizeManager prefix used by its methods. The global copy at
// 0x009B9EC0 retains its separate 0x1C8-byte owner. +0x1B4/+0x1B8 are
// next/previous links of one intrusive ring, not two arrays; the live length
// remains dynamic. 0x007B5870 updates its count at +0x1BC.
// 0x007AEB10 reads +0x1C0 as an owned object, calls its deleting destructor
// through vtable slot 0, and clears the pointer. Unsigned zero stores during
// initialisation are the same pointer reset, not a conflicting field type.
// The constructor at 0x007B57C0 embeds the instance at +8 and the record
// at +1C. 0x0056F2B0 reads 139 signed WORDs from that record; 0x00581C20
// resets them. 0x0067F800 reads seven DWORD levels and a separate bit mask
// from record+0x118. The indexed stores do not check their upper bound.
// The same FEPlayerCarDB customization record is copied here at +0x1C
// (0x007C3802..0x007C380A, 0x66 DWORDs). Its tuning data is exactly three rows of seven
// floats: 0x005762F0..0x00576313; +0x18C is a row index, +0x190 a name
// hash, +0x194 a byte sentinel. Bulk DWORD copies/fills remain raw.
// Both bytes of the embedded handle flags WORD remain separate fields so
// byte accesses retain their original width. +8/+0x14 are still opaque.
struct __attribute__((may_alias)) CarCustomizeManager {
    unsigned field_0;
    void* field_4;
    unsigned unk_8;
    void* field_c;
    void* field_10;
    unsigned unk_14;
    unsigned char field_18;
    unsigned char field_19;  // Upper byte of the embedded handle flags WORD.
    unsigned short field_1a;  // Borrowed cursor count: 0x00452BBB/0x00452BD6, WORD wrapping.
    std::int16_t field_1c[139];
    unsigned char unk_132[2];
    unsigned field_134[7];
    unsigned field_150;
    float field_154[21];
    unsigned field_1a8;
    unsigned field_1ac;
    unsigned char field_1b0;
    unsigned char unk_1b1[3];
    void* field_1b4;
    void* field_1b8;
    int field_1bc;
    void* field_1c0;

    // These operations own the embedded collection credit and the staged ride.
    CarCustomizeManager* InitializeState();
    void DestroyState();
    void RefreshGarage();
    void ClearStagedChangesAndRefresh();
    void PublishPart(unsigned index, void* item);
    void StoreAndPublishPart(unsigned index, void* item);
    void StoreAndPublishIncoming(const volatile unsigned* arguments);

    void LoadPreview(unsigned mode, void* car);
    void LoadPreviewIncoming(const volatile unsigned* arguments);
    static unsigned NFS_THISCALL SelectedVehicleRenderRecordIndex(CarCustomizeManager* self);

    void QueuePart(unsigned code);
    void QueueAvailablePart(unsigned code);
    void QueueAvailablePartIncoming(const volatile unsigned* argument);
    void TogglePairedStyleParts();

    void ReplacePendingPart(SelectablePartRecord* selected);
    bool RemovePendingPart(SelectedPartNode* node);
    void ReleaseAttachedPreview();
    int PendingPartsCost(int mode);
    void ApplyPendingParts();
    void ApplyPreviewLevel(unsigned slot, unsigned value);
    void CommitCustomizationLevel(unsigned slot, unsigned value);
    void CommitCustomizationLevelIncoming(const volatile unsigned* arguments);
    bool HasPendingCustomization();
    void RefreshUpgradeSelections();
    void PruneUnretainedParts();
    void BuildUpgradeRows(unsigned kind, SelectablePartList* list);
    void BuildUpgradeRowsIncoming(const volatile unsigned* arguments);

    static CarCustomizeManager* Instance();
    SelectedPartNode* FindPartBySlot(const SelectablePartRecord* probe);
    SelectedPartNode* FindMatchingPart(const SelectablePartRecord* probe);
    SelectedPartNode* FindPartSlot(unsigned code);
    static void* NFS_STDCALL InstalledPart(unsigned code);
    unsigned PartCaptionHash(int part, const int& index);
    void CollectSelectableParts(const unsigned& kind, SelectablePartList* const& list,
                               const unsigned& wanted);

private:
    void RefreshUpgradeGroup(unsigned group);
    SelectablePartRecord* SavePendingPart(customization_cart::PendingPartCarrier*,
        SelectablePartRecord* selected);
    SelectablePartRecord* MakePendingPartSnapshot(SelectablePartRecord* selected);
    void AppendPendingPart(SelectablePartRecord* selected, SelectablePartRecord* saved);

    void SettlePendingPart(customization_cart::PendingPartCarrier*,
        SelectablePartRecord* heldPart);
    void PublishPendingPart(SelectablePartRecord* heldPart, void* heldStats);
    void ClearPendingCarriers();

    struct StateLifetime;
    static void ConstructState(void*);
    static void DestroyStateBody(void*);
    static void ReleaseStateHandle(void*);
    void ReplayStagedChanges();

    bool IsInstalledPart(SelectablePartRecord* row, unsigned& kind,
                         const unsigned& kindArgument);
    void FinishSelectablePart(SelectablePartRecord* row, unsigned& kind,
                              const unsigned& kindArgument,
                              SelectablePartList* const& listArgument);
};
static_assert(offsetof(CarCustomizeManager, field_0) == 0x0);
static_assert(offsetof(CarCustomizeManager, field_4) == 0x4);
static_assert(offsetof(CarCustomizeManager, unk_8) == 0x8);
static_assert(offsetof(CarCustomizeManager, field_c) == 0xc);
static_assert(offsetof(CarCustomizeManager, field_10) == 0x10);
static_assert(offsetof(CarCustomizeManager, field_18) == 0x18);
static_assert(offsetof(CarCustomizeManager, field_1a) == 0x1a);
static_assert(offsetof(CarCustomizeManager, field_1c) == 0x1c);
static_assert(offsetof(CarCustomizeManager, field_134) == 0x134);
static_assert(offsetof(CarCustomizeManager, field_150) == 0x150);
static_assert(offsetof(CarCustomizeManager, field_154) == 0x154);
static_assert(offsetof(CarCustomizeManager, field_1a8) == 0x1a8);
static_assert(offsetof(CarCustomizeManager, field_1ac) == 0x1ac);
static_assert(offsetof(CarCustomizeManager, field_1b0) == 0x1b0);
static_assert(offsetof(CarCustomizeManager, field_1b4) == 0x1b4);
static_assert(offsetof(CarCustomizeManager, field_1b8) == 0x1b8);
static_assert(offsetof(CarCustomizeManager, field_1bc) == 0x1bc);
static_assert(offsetof(CarCustomizeManager, field_1c0) == 0x1c0);
static_assert(sizeof(CarCustomizeManager) == 0x1c4);

}  // namespace nfs::frontend
