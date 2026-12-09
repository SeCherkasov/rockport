#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::world {

// Prefix of the 0x5C-stride records loaded by 0x0072BD60. Field widths
// are witnessed by 0x00727EE0, 0x00730BF0 and 0x007310B0; the prefix
// establishes no table count, index domain, allocation or callback bound.
struct TrackStreamerSectionPrefix {
    uint8_t unk_00[8];
    int16_t identifier;
    uint8_t visited;
    uint8_t flags;
    uint32_t state;
    uint8_t unk_10[8];
    uint32_t byte_size;
    uint8_t unk_1c[0x1c];
    int32_t stamp;
    void* field_3c;
    uint32_t field_40;
    uint8_t unk_44[8];
    void* data;
    uint32_t field_50;
    uint32_t field_54;
    void* scenery_section;
};
static_assert(offsetof(TrackStreamerSectionPrefix, identifier) == 0x08);
static_assert(offsetof(TrackStreamerSectionPrefix, visited) == 0x0a);
static_assert(offsetof(TrackStreamerSectionPrefix, flags) == 0x0b);
static_assert(offsetof(TrackStreamerSectionPrefix, state) == 0x0c);
static_assert(offsetof(TrackStreamerSectionPrefix, byte_size) == 0x18);
static_assert(offsetof(TrackStreamerSectionPrefix, stamp) == 0x38);
static_assert(offsetof(TrackStreamerSectionPrefix, field_40) == 0x40);
static_assert(offsetof(TrackStreamerSectionPrefix, data) == 0x4c);
// The copied section stride is 0x5C (0x0072BDDA). These fields establish
// no record count or allocation bound. +0x54 is also read as pointer bits
// by 0x00727DE0; consumers preserve that scalar access type explicitly.
static_assert(offsetof(TrackStreamerSectionPrefix, field_3c) == 0x3c);
static_assert(offsetof(TrackStreamerSectionPrefix, field_50) == 0x50);
static_assert(offsetof(TrackStreamerSectionPrefix, field_54) == 0x54);
static_assert(offsetof(TrackStreamerSectionPrefix, scenery_section) == 0x58);

// Variable-length bundle: signed count +0x13, stride-8 entries +0x14.
// 0x0072BE69 resolves the WORD key; 0x0072BE81 stores the section pointer.
// 0x0072C2D3 loads it again. Neither prefix supplies a count bound.
struct TrackStreamerBundleEntry {
    uint16_t key;
    uint8_t unk_02[2];
    unsigned char* section;
};
struct TrackStreamerBundlePrefix {
    uint8_t unk_00[0x13];
    int8_t count;
};
static_assert(offsetof(TrackStreamerBundleEntry, key) == 0);
static_assert(offsetof(TrackStreamerBundleEntry, section) == 4);
static_assert(sizeof(TrackStreamerBundleEntry) == 8);
static_assert(offsetof(TrackStreamerBundlePrefix, count) == 0x13);
static_assert(sizeof(TrackStreamerBundlePrefix) == 0x14);
static_assert(sizeof(void*) == 4);
static_assert(sizeof(TrackStreamerSectionPrefix) == 0x5c);

}  // namespace nfs::world
