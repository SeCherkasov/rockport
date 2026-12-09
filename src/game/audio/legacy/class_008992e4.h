#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

// The class whose vtable is at 0x008992E4, as its methods read it: the body
// at 0x004F5200 stores it at +0x00 (at 0x004F5213). Offsets are from the
// bodies at 0x004F5200; the size is not known (no allocation site read).
struct Class_008992E4 {
    unsigned field_0;
    unsigned char pad_4[0xc];
    struct SourceRecord {
        unsigned firstWord;
        float second;
        float third;
    };
    SourceRecord source;
    static SourceRecord* NFS_THISCALL SourceRecordEntry(Class_008992E4*);
    unsigned char pad_1c[0x4];
    unsigned field_20;
};

static_assert(offsetof(Class_008992E4, field_0) == 0x0);
static_assert(offsetof(Class_008992E4, source) == 0x10);
static_assert(offsetof(Class_008992E4::SourceRecord, second) == 4);
static_assert(offsetof(Class_008992E4::SourceRecord, third) == 8);
static_assert(sizeof(Class_008992E4::SourceRecord) == 0xc);
static_assert(offsetof(Class_008992E4, field_20) == 0x20);

}  // namespace nfs::audio
