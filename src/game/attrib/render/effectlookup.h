#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::attrib {

struct CollectionHandle;
struct CollectionRef;

// EffectLookup, as its methods read it. Offsets are from the bodies at
// 0x006A7820; the size is not known.
struct EffectLookup {
    unsigned char pad_0[0xc];
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;

    // Rebind the cached reference for the subject, attribute and context.
    static void NFS_THISCALL Resolve(EffectLookup* self, CollectionHandle* context,
        CollectionHandle* subject, unsigned key) __attribute__((force_align_arg_pointer));

private:
    bool Matches(CollectionHandle* context, CollectionHandle* subject, unsigned key) const;
    void ResetAnswer(CollectionRef& empty);
    void AssignMatch(void* found);
};
static_assert(offsetof(EffectLookup, field_c) == 0xc);
static_assert(offsetof(EffectLookup, field_10) == 0x10);
static_assert(offsetof(EffectLookup, field_14) == 0x14);
static_assert(offsetof(EffectLookup, field_18) == 0x18);
static_assert(offsetof(EffectLookup, field_1c) == 0x1c);

}  // namespace nfs::attrib
