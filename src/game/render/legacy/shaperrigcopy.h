#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::render {

// DWORD copy window from 0x004FC940 and stores from 0x004FC990.
// Index arithmetic uses stride 0x1C; the +1C word is deliberately included.
// This prefix describes accesses, not an allocation size or index bound.
struct ShaperRigCopyWindow {
    unsigned char unk_00[4];
    uint32_t field_04_bits;
    uint32_t field_08_bits;
    uint32_t field_0C_bits;
    uint32_t field_10_bits;
    uint32_t field_14_bits;
    uint32_t field_18_bits;
    uint32_t field_1C_bits;
};
static_assert(offsetof(ShaperRigCopyWindow, field_04_bits) == 0x04);
static_assert(offsetof(ShaperRigCopyWindow, field_08_bits) == 0x08);
static_assert(offsetof(ShaperRigCopyWindow, field_0C_bits) == 0x0C);
static_assert(offsetof(ShaperRigCopyWindow, field_10_bits) == 0x10);
static_assert(offsetof(ShaperRigCopyWindow, field_14_bits) == 0x14);
static_assert(offsetof(ShaperRigCopyWindow, field_18_bits) == 0x18);
static_assert(offsetof(ShaperRigCopyWindow, field_1C_bits) == 0x1C);

}  // namespace nfs::render
