#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::runtime {

// CODEINE's run-coded diagnostic stream. Its slot records follow this header
// at +0x30 with stride 0x24; the bit payload starts after those records.
struct __attribute__((may_alias)) CodeineRecordStream {
    unsigned magic;
    unsigned unk_04;
    unsigned writeBit;
    unsigned payloadOffset;
    unsigned readBit;
    unsigned storageBytes;
    unsigned slotCount;
    unsigned live;
    unsigned promisedFields;
    unsigned fieldsRead;
    unsigned shortRead;
    unsigned unk_2c;

    static unsigned NFS_THISCALL ReadBits(const CodeineRecordStream* self,
                                         int offset, int count);
    static unsigned NFS_THISCALL Initialize(CodeineRecordStream* self,
                                           unsigned totalBytes, unsigned slots,
                                           unsigned live);
};
static_assert(sizeof(CodeineRecordStream) == 0x30);
static_assert(offsetof(CodeineRecordStream, writeBit) == 8);
static_assert(offsetof(CodeineRecordStream, payloadOffset) == 0xc);
static_assert(offsetof(CodeineRecordStream, readBit) == 0x10);
static_assert(offsetof(CodeineRecordStream, storageBytes) == 0x14);
static_assert(offsetof(CodeineRecordStream, slotCount) == 0x18);
static_assert(offsetof(CodeineRecordStream, live) == 0x1c);
static_assert(offsetof(CodeineRecordStream, promisedFields) == 0x20);
static_assert(offsetof(CodeineRecordStream, fieldsRead) == 0x24);
static_assert(offsetof(CodeineRecordStream, shortRead) == 0x28);

}  // namespace nfs::runtime
