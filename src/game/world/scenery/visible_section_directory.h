#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world {
struct VisibleSectionBoundary;
// Observed region prefix; its variable word slots begin at +0x12.
struct __attribute__((may_alias)) VisibleSectionRegion {
    VisibleSectionRegion* next;
    VisibleSectionRegion* previous;
    VisibleSectionBoundary* boundary;
    short key;
    signed char highWaterCount;
    signed char wordCapacity;
    short wordCount;

    static void NFS_THISCALL AddWord(VisibleSectionRegion*, int number)
        __attribute__((force_align_arg_pointer));
};

struct VisibleSectionChangeList;
struct VisibleSectionCollectionArguments;
struct VisibleSectionApplyArguments;
// Runtime prefix only: the region ring and the active overlay's undo storage.
struct __attribute__((may_alias)) VisibleSectionDirectory {
    unsigned char unk_00[0x10];
    VisibleSectionRegion* firstRegion;
    VisibleSectionRegion* lastRegion;
    unsigned char unk_18[0x40];
    void* activeOverlay;
    VisibleSectionChangeList* undoChanges;

    static void* NFS_THISCALL FindRegionByKey(VisibleSectionDirectory*, int number)
        __attribute__((force_align_arg_pointer));
    static unsigned NFS_THISCALL MeasureRegionBlocks(VisibleSectionDirectory*, int number)
        __attribute__((force_align_arg_pointer));

    int CollectSections(volatile VisibleSectionCollectionArguments& incoming);
    void ApplyChanges(volatile VisibleSectionApplyArguments& incoming);
    VisibleSectionRegion* FindRegion(volatile unsigned& actualPointBits);
    void DeactivateOverlay();
};
// Original entries borrow their physical argument cells across output writes.
int NFS_THISCALL CollectVisibleSections(void*, void*, short*, int);
void NFS_THISCALL ApplyVisibleSectionChanges(void*, void*, void*);
void* NFS_THISCALL FindVisibleSectionRegion(void*, const float*);
void NFS_THISCALL DeactivateVisibleSectionOverlay(void*);
static_assert(offsetof(VisibleSectionRegion, boundary) == 0x8);
static_assert(offsetof(VisibleSectionRegion, key) == 0xc);
static_assert(offsetof(VisibleSectionRegion, highWaterCount) == 0xe);
static_assert(offsetof(VisibleSectionRegion, wordCapacity) == 0xf);
static_assert(offsetof(VisibleSectionRegion, wordCount) == 0x10);

}  // namespace nfs::world
