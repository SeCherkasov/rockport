#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::message {

// E911Call in table metadata8A6708, with its table at8A6714. Destructor637930
// plants it at +0x00 on entry (0x0063794F) and 0x008A66F8 on the way out;
// the offsets are from that body. The size is not known.
struct E911CallEvent {
    unsigned field_0;
    unsigned unk_04;
    unsigned vectorBits[3];
    unsigned field_14;
    unsigned field_18;
    void* field_1c;
    unsigned field_20;
    void* field_24;

    static void NFS_THISCALL Release(E911CallEvent* self);

    __attribute__((noipa, force_align_arg_pointer))
    E911CallEvent* Retire(const volatile unsigned char& flags);
    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    E911CallEvent* NFS_THISCALL RetireStorage(E911CallEvent* self, unsigned flags);
};
static_assert(offsetof(E911CallEvent, field_0) == 0x0);
static_assert(offsetof(E911CallEvent, vectorBits) == 0x8);
static_assert(offsetof(E911CallEvent, field_14) == 0x14);
static_assert(offsetof(E911CallEvent, field_18) == 0x18);
static_assert(offsetof(E911CallEvent, field_1c) == 0x1c);
static_assert(offsetof(E911CallEvent, field_20) == 0x20);
static_assert(offsetof(E911CallEvent, field_24) == 0x24);

}  // namespace nfs::message
