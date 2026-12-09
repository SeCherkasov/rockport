#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::net {

// The class whose vtable is at 0x00894274 (stored in [this] at 0x004626FF and
// 0x004627A6). Offsets are from the body at 0x0045D280; the size is not known.
// +0x00, +0x04 and +0x08 are from 0x00462790.
struct MessageRecordQueue {
    static int NFS_THISCALL Drain(MessageRecordQueue* queue);

    static constexpr int recordBytes = 0x7fc;
    unsigned field_0;
    void* field_4;
    void* field_8;
    unsigned char pad_c[0x2c4];
    int recordCount;
    int readIndex;
    unsigned char dispatching;
    unsigned char pad_2d9[0x3];
    unsigned char* records;
};
static_assert(offsetof(MessageRecordQueue, field_0) == 0x0);
static_assert(offsetof(MessageRecordQueue, field_4) == 0x4);
static_assert(offsetof(MessageRecordQueue, field_8) == 0x8);
static_assert(offsetof(MessageRecordQueue, recordCount) == 0x2d0);
static_assert(offsetof(MessageRecordQueue, readIndex) == 0x2d4);
static_assert(offsetof(MessageRecordQueue, dispatching) == 0x2d8);
static_assert(offsetof(MessageRecordQueue, records) == 0x2dc);

}  // namespace nfs::net
