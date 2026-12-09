#pragma once

#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {

// RapSheetRS.fng, table89E5D0; factory571020 allocates exactly the base extent.
struct __attribute__((may_alias)) RapSheetSummaryScreen {
    BaseScreen base;

    static RapSheetSummaryScreen* __attribute__((naked, noipa)) Create(void* setup);
    static RapSheetSummaryScreen* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Construct(RapSheetSummaryScreen* self, void* setup);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        DestroyEntry(RapSheetSummaryScreen* self);
    static RapSheetSummaryScreen* NFS_THISCALL __attribute__((naked, noipa))
        Delete(RapSheetSummaryScreen* self, unsigned flags);

    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        PublishFields(RapSheetSummaryScreen* self);
    static void NFS_THISCALL __attribute__((naked, noipa))
        HandleMessage(RapSheetSummaryScreen* self, unsigned message, unsigned, unsigned, unsigned);

private:
    void PublishStatistics(unsigned char* profile);
    void PublishSummaryLine(unsigned char* profile);
    static void __attribute__((noipa, force_align_arg_pointer))
        HandleBorrowed(volatile unsigned* arguments);
    struct Lifetime;
    static RapSheetSummaryScreen* __attribute__((noipa, force_align_arg_pointer))
        CreateBorrowed(void* const volatile& setup);
    static RapSheetSummaryScreen* __attribute__((noipa, force_align_arg_pointer))
        DeleteFromFlags(RapSheetSummaryScreen* self, const volatile unsigned char& flags);
};
static_assert(sizeof(RapSheetSummaryScreen) == 0x2c);
static_assert(offsetof(RapSheetSummaryScreen, base) == 0);
static_assert(offsetof(BaseScreen, packageName) == 0x10);

}  // namespace nfs::frontend
