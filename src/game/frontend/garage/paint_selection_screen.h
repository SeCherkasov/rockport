#pragma once
#include "game/frontend/garage/customization_parts_screen.h"

namespace nfs::frontend {
struct __attribute__((may_alias)) PaintRingLink {
    PaintRingLink* next;
    PaintRingLink* previous;
};
struct __attribute__((may_alias)) PaintOption {
    unsigned table;
    PaintRingLink link;
    void* part;
    unsigned slot;
    unsigned unk_14;
    unsigned kind;
    unsigned char special;
    unsigned char unk_1d[3];
    unsigned state;
    unsigned unk_24;
    unsigned char trailing;
    unsigned char unk_29[3];
};
// Create5718C0 establishes the complete 0x1C0 allocation. The accepted
// customization prefix remains responsible for its embedded scroller/rows.
struct __attribute__((may_alias)) PaintSelectionScreen {
    CustomizationPartsScreen parts;
    unsigned char namedPalette;
    unsigned char unk_1bd[3];

    PaintSelectionScreen* Initialize(const void* setup);
    void Destroy();
    PaintSelectionScreen* Delete(const volatile unsigned& flags);
    static PaintSelectionScreen* Create(const void* const volatile& setup);
    void RefreshSelection();
    void BuildPaintRows(const volatile unsigned& wanted);
    void RefreshHeader();
    void HandleMessage(unsigned message,void* first,void* second,void* third);
private:
    struct Lifetime;
    struct Allocation;
    struct PaintList;
    static void ConstructBody(void*);
    static void ReleaseBase(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    static void GatherAndAppend(void*);
    static void ReleaseCandidates(void*);
    static unsigned PaletteMessage(unsigned category);
    void PublishPaintCounters();
    unsigned ReadCurrentPalette(unsigned slot);
    void CompareNamedPalette(void* part);
    void BuildDefaultPaint(unsigned slot);
    void AppendMatchingPaints(PaintList& list,int swatchKind);
    void SelectPaintRow(int row);
    void PublishPartTitle();
    void PublishPreviewWhenDue();
    void TogglePalette();
};
static_assert(sizeof(PaintRingLink)==8);
static_assert(sizeof(PaintOption)==0x2c);
static_assert(offsetof(PaintOption,part)==0xc);
static_assert(offsetof(PaintOption,state)==0x20);
static_assert(sizeof(PaintSelectionScreen)==0x1c0);
static_assert(offsetof(PaintSelectionScreen,namedPalette)==0x1bc);
} // namespace nfs::frontend
