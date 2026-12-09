#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::message {

// Vector in metadata8A6E54, with its vtable at8A6E5C. The
// table is stored at +0x0 by 0x006227D0, 0x00622860. Offsets are from the
// bodies at 0x006227D0, 0x00622860; the size is not known (no allocation
// read).
struct VectorEvent {
    // Three raw four-word blocks and three words form the native RET 0x3C packet.
    struct Payload { unsigned word[15]; };
    __attribute__((noipa, force_align_arg_pointer))
    VectorEvent* Initialize(const Payload& payload);
    __attribute__((noipa, force_align_arg_pointer))
    void Destroy();
    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    VectorEvent* NFS_THISCALL ConstructStorage(VectorEvent* self, Payload payload);
    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    void NFS_THISCALL DestroyStorage(VectorEvent* self);

    unsigned field_0;
    unsigned field_4;
    unsigned char pad_8[0x4];
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned char pad_18[0x4];
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned char pad_28[0x4];
    unsigned field_2c;
    unsigned field_30;
    unsigned field_34;
    unsigned field_38;
    unsigned char pad_3c[0x4];
    unsigned field_40;

    __attribute__((noipa, force_align_arg_pointer))
    VectorEvent* Retire(const volatile unsigned char& flags);
    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    VectorEvent* NFS_THISCALL RetireStorage(VectorEvent* self, unsigned flags);
};
static_assert(sizeof(VectorEvent::Payload) == 0x3c);
static_assert(offsetof(VectorEvent, field_0) == 0x0);
static_assert(offsetof(VectorEvent, field_4) == 0x4);
static_assert(offsetof(VectorEvent, field_c) == 0xc);
static_assert(offsetof(VectorEvent, field_10) == 0x10);
static_assert(offsetof(VectorEvent, field_14) == 0x14);
static_assert(offsetof(VectorEvent, field_1c) == 0x1c);
static_assert(offsetof(VectorEvent, field_20) == 0x20);
static_assert(offsetof(VectorEvent, field_24) == 0x24);
static_assert(offsetof(VectorEvent, field_2c) == 0x2c);
static_assert(offsetof(VectorEvent, field_30) == 0x30);
static_assert(offsetof(VectorEvent, field_34) == 0x34);
static_assert(offsetof(VectorEvent, field_38) == 0x38);
static_assert(offsetof(VectorEvent, field_40) == 0x40);

}  // namespace nfs::message
