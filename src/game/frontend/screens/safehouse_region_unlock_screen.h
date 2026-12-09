#pragma once

#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/career/rap_sheet_rival_streamer.h"
#include <cstddef>

namespace nfs::frontend {
// Existing table89C3FC owner registered for SafehouseRegionUnlock.fng.
// Factory5714A0 proves the complete 0x70-byte allocation, including the streamer.
struct __attribute__((may_alias)) SafehouseRegionUnlockScreen {
    BaseScreen base;
    void* portraitWidget;
    void* descriptionWidget;
    void* extraWidget;
    RapSheetRivalStreamer rivals;

    static SafehouseRegionUnlockScreen* __attribute__((naked, noipa)) Create(void* setup);
    static SafehouseRegionUnlockScreen* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer))
        Construct(SafehouseRegionUnlockScreen* self, void* setup);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Destroy(SafehouseRegionUnlockScreen* self);
    static SafehouseRegionUnlockScreen* NFS_THISCALL __attribute__((naked, noipa))
        Delete(SafehouseRegionUnlockScreen* self, unsigned flags);
    // Native5484B0: resolve widgets, update the region caption, refresh rivals.
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Rebind(SafehouseRegionUnlockScreen* self);
private:
    struct Lifetime;
    static SafehouseRegionUnlockScreen* __attribute__((noipa, force_align_arg_pointer))
        CreateBorrowed(void* const volatile& setup);
    static SafehouseRegionUnlockScreen* __attribute__((noipa, force_align_arg_pointer))
        DeleteFromFlags(SafehouseRegionUnlockScreen* self,
                        const volatile unsigned char& flags);
    void ResolveWidgets();
    void PublishRegionHeading();
    void BindRivalWidgets();
    void InitializeRivals(void* owner);
    void RequestRivalPack();
};
static_assert(sizeof(SafehouseRegionUnlockScreen) == 0x70);
static_assert(offsetof(SafehouseRegionUnlockScreen, base) == 0);
static_assert(offsetof(SafehouseRegionUnlockScreen, portraitWidget) == 0x2c);
static_assert(offsetof(SafehouseRegionUnlockScreen, descriptionWidget) == 0x30);
static_assert(offsetof(SafehouseRegionUnlockScreen, extraWidget) == 0x34);
static_assert(offsetof(SafehouseRegionUnlockScreen, rivals) == 0x38);
}  // namespace nfs::frontend
