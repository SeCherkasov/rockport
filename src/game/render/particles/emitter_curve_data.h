#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::render {

// 0x0050C160 reads WORD [wrapper+0x8+0x9C]. Only this prefix extent and
// field width are evidenced; unk_00 is opaque source data, not padding or a
// NUL-terminated string, and this type does not describe record capacity.
struct EmitterDataRecordPrefix {
    unsigned char unk_00[0x9c];
    uint16_t field_9c;
};

static_assert(offsetof(EmitterDataRecordPrefix, field_9c) == 0x9c);

// EmitterCurveData, as its methods read it. Offsets are from the
// bodies at 0x004FE5E0; the size is not known (no constructor read).
struct EmitterCurveData {
    EmitterCurveData* Initialize(unsigned collectionKey);
    void CalculateCurveBases();

    unsigned char pad_0[0x4];
    int field_4;
    void* sourceRecord;
};

static_assert(offsetof(EmitterCurveData, field_4) == 0x4);
static_assert(offsetof(EmitterCurveData, sourceRecord) == 0x8);

}  // namespace nfs::render
