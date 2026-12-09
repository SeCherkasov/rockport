#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world {

// WTrigger, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
struct WTrigger {
    unsigned char pad_0[0x10];
    union { unsigned field_10; unsigned flags; };
    float field_14;
    union { unsigned field_18; void* eventList; };
    unsigned char pad_1c[0x14];
    int field_30;
    int field_34;
    int field_38;

    // Native 7668A0: ECX object, one key word, RET4; the full flags word
    // remains the reply after the event-list callback.
    static unsigned NFS_THISCALL FireEvents(WTrigger* trigger, unsigned key);

    // 783180: retain the old four-word box, then publish three position words.
    // Only AL is the answer; the original two argument homes remain live.
    static bool NFS_THISCALL MoveGridElement(
        void* self, const unsigned* position, void* element);

private:
    struct GridRelocation;
};
static_assert(offsetof(WTrigger, field_10) == 0x10);
static_assert(offsetof(WTrigger, field_14) == 0x14);
static_assert(offsetof(WTrigger, field_18) == 0x18);
static_assert(offsetof(WTrigger, field_30) == 0x30);
static_assert(offsetof(WTrigger, field_34) == 0x34);
static_assert(offsetof(WTrigger, field_38) == 0x38);

}  // namespace nfs::world
