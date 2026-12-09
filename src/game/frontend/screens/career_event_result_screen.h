#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {

// The class whose vtable is at 0x008A0F0C.
// It is written at +0 by 0x0058E490 (at 0x0058E4CF).
// The table holds 0x005A7D20.
// Offsets are from the bodies at 0x0058E490, 0x0056A5E0, 0x0056A670, 0x0057D750;
// the size is not known.
struct CareerEventResultScreen {
    static CareerEventResultScreen* Create(void* setup)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static CareerEventResultScreen* NFS_THISCALL Construct(CareerEventResultScreen* self, void* setup)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));

    // Messages from the installed 8A0F0C table select and advance result display.
    void HandleMessage(unsigned message)
        __attribute__((noipa, force_align_arg_pointer));
    static void NFS_THISCALL HandleMessageEntry(CareerEventResultScreen* self,
        unsigned message, unsigned unk08, unsigned unk0c, unsigned unk10)
        __attribute__((naked, noinline));

    // Advance the blacklist or pursuit ticker selected by HandleMessage.
    void AdvanceMilestoneTicker() __attribute__((noipa, force_align_arg_pointer));
    void AdvancePursuitTicker() __attribute__((noipa, force_align_arg_pointer));
    static void NFS_THISCALL AdvanceMilestoneTickerEntry(CareerEventResultScreen*)
        __attribute__((naked, noipa));
    static void NFS_THISCALL AdvancePursuitTickerEntry(CareerEventResultScreen*)
        __attribute__((naked, noipa));

    // Destroy publishes this screen's table before the shared base teardown.
    __attribute__((noipa, force_align_arg_pointer)) unsigned Destroy();
    __attribute__((noipa, force_align_arg_pointer))
    CareerEventResultScreen* Release(const volatile unsigned char& flags);
    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    unsigned NFS_THISCALL DestroyStorage(CareerEventResultScreen* self);
    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    CareerEventResultScreen* NFS_THISCALL DeleteStorage(CareerEventResultScreen* self, unsigned flags);

    BaseScreen base;
    void* field_2c;
    unsigned char pad_30[0x4];
    unsigned char field_34;
    unsigned char pad_35[0x3];
    union { int field_38; int tickerIndex; };
    unsigned field_3c;

private:
    static unsigned AdvanceMilestoneTickerIncoming(CareerEventResultScreen*,
        volatile unsigned* originalStack, unsigned savedEsi, unsigned savedEdi)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned AdvancePursuitTickerIncoming(CareerEventResultScreen*,
        volatile unsigned* originalStack, unsigned savedEbx)
        __attribute__((noipa, force_align_arg_pointer));
    struct ResultMessage;
    static void HandleMessageIncoming(CareerEventResultScreen*, unsigned,
        volatile unsigned*, volatile int*)
        __attribute__((noipa, force_align_arg_pointer));
    struct Creation;
    struct Initialization;
    static CareerEventResultScreen* CreateBorrowed(void* const volatile* setup)
        __attribute__((noipa, force_align_arg_pointer));
};

static_assert(offsetof(CareerEventResultScreen, base) == 0);
static_assert(sizeof(BaseScreen) == 0x2c);
static_assert(sizeof(CareerEventResultScreen) == 0x40);
static_assert(offsetof(CareerEventResultScreen, field_2c) == 0x2c);
static_assert(offsetof(CareerEventResultScreen, field_34) == 0x34);
static_assert(offsetof(CareerEventResultScreen, field_38) == 0x38);
static_assert(offsetof(CareerEventResultScreen, tickerIndex) == 0x38);
static_assert(offsetof(CareerEventResultScreen, field_3c) == 0x3c);

}  // namespace nfs::frontend
