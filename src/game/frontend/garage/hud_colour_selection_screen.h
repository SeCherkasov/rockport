#pragma once

#include "game/frontend/garage/customization_parts_screen.h"

namespace nfs::frontend {

struct __attribute__((may_alias)) HudColourRow {
    IconPanelItem item;
    void* option;
    unsigned colour;
};
static_assert(sizeof(HudColourRow) == 0x54);
static_assert(offsetof(HudColourRow, option) == 0x4c);
static_assert(offsetof(HudColourRow, colour) == 0x50);

struct __attribute__((may_alias)) HudColourLink {
    HudColourLink* next;
    HudColourLink* previous;
};

// Native table 8B7EC4 and factory 571860 establish the complete 0x1d0 image.
struct __attribute__((may_alias)) HudColourSelectionScreen {
    CustomizationPartsScreen parts;
    HudColourLink colours;
    HudColourRow* selectedColour;
    void* selectionMarker;
    unsigned char unloadHudPacks;
    unsigned char unk_1cd[3];

    HudColourSelectionScreen* Initialize(const void* setup);
    void Destroy();
    HudColourSelectionScreen* Delete(const volatile unsigned& flags);
    static HudColourSelectionScreen* Create(const void* const volatile& setup);
    void Setup();
    void HandleMessage(const volatile unsigned* arguments);
    void StepColour(volatile unsigned& direction);
    void RebuildColourRows();
    void PublishCarColours();
    void RefreshHeader();

private:
    struct Lifetime;
    struct Allocation;
    struct RowConstruction;
    static void ConstructBody(void*);
    static void DestroyBody(void*);
    static void ReleaseStages(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    static void ConstructRow(void*);
    static void ReleaseRow(void*);
    HudColourRow* CreateColourRow(void* option);
    void AppendColourRow(HudColourRow* row);
    void PlaceSelectionMarker(volatile unsigned* downCell = nullptr);
    void ResetScroll();
    void SelectInitialCategory();
    void ReturnToPreviousPackage();
    void DiscardHudChanges();
};
static_assert(sizeof(HudColourSelectionScreen) == 0x1d0);
static_assert(offsetof(HudColourSelectionScreen, colours) == 0x1bc);
static_assert(offsetof(HudColourSelectionScreen, selectedColour) == 0x1c4);
static_assert(offsetof(HudColourSelectionScreen, selectionMarker) == 0x1c8);
static_assert(offsetof(HudColourSelectionScreen, unloadHudPacks) == 0x1cc);

} // namespace nfs::frontend
