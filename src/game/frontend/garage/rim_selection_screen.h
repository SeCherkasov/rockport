#pragma once

#include "game/frontend/garage/customization_parts_screen.h"

namespace nfs::frontend {

struct __attribute__((may_alias)) RimOptionLink {
    RimOptionLink* next;
    RimOptionLink* previous;
};

// Gathered selectable-part prefix, shared by the accepted garage providers.
struct __attribute__((may_alias)) RimOption {
    unsigned table;
    RimOptionLink link;
    void* record;
    unsigned index;
    int level;
    unsigned char unk_18[8];
    unsigned status;
};

// Native factory5719E0 proves the complete 0x1C8-byte allocation.
struct __attribute__((may_alias)) RimSelectionScreen {
    CustomizationPartsScreen parts;
    int diameter;
    int minimumDiameter;
    int maximumDiameter;

    RimSelectionScreen* Initialize(const void* setup);
    void Destroy();
    RimSelectionScreen* Delete(const volatile unsigned& flags);
    static RimSelectionScreen* Create(const void* const volatile& setup);
    void Setup();
    void RebuildRows(int position);
    void RebuildRowsArgument(volatile int& position);
    void StepDiameter(int direction);
    void RefreshHeader();
    unsigned CategoryFilter() const;
    void HandleMessage(unsigned message, void* first, void* second, void* third);

private:
    struct Lifetime;
    struct Allocation;
    struct CandidateRows;
    static void ConstructBody(void*);
    static void ReleaseBase(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    static void PopulateRows(void*);
    static void ReleaseCandidates(void*);
    void BindDiameterButtons();
    void ReadDiameterRange();
    void RestoreDiameter();
    void AppendMatchingRows(CandidateRows&);
    void SelectRebuiltRow(volatile int& position);
    void RebuildCurrentSelection();
    void HidePartLabels();
    void PublishPartLabels(RimOption* option);
};

static_assert(sizeof(RimOptionLink) == 8);
static_assert(offsetof(RimOption, record) == 0xc);
static_assert(offsetof(RimOption, level) == 0x14);
static_assert(offsetof(RimOption, status) == 0x20);
static_assert(sizeof(RimSelectionScreen) == 0x1c8);
static_assert(offsetof(RimSelectionScreen, diameter) == 0x1bc);
static_assert(offsetof(RimSelectionScreen, minimumDiameter) == 0x1c0);
static_assert(offsetof(RimSelectionScreen, maximumDiameter) == 0x1c4);

} // namespace nfs::frontend
