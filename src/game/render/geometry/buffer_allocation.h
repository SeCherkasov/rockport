#pragma once
#include <cstddef>

namespace nfs::file {
struct StreamingRequestSlot;
}

namespace nfs::render {

// Binary resource record used to test and enumerate loaded buffer addresses.
struct __attribute__((may_alias)) BufferAllocation {
    unsigned volatile alignment;
    unsigned char unk_04[0x10];
    unsigned volatile unk_14;
    unsigned unk_18;
    unsigned volatile bufferAddress;
    void* volatile companion;
    unsigned char unk_24[0x20];

    void Initialize();
    bool IsWithin(unsigned start, unsigned bytes) const;
    int AppendAddresses(unsigned* output, int index) const;
    unsigned AlignSize(unsigned bytes) const;
    ::nfs::file::StreamingRequestSlot* ReserveSlot();
};
static_assert(offsetof(BufferAllocation, alignment) == 0);
static_assert(offsetof(BufferAllocation, unk_14) == 0x14);
static_assert(offsetof(BufferAllocation, bufferAddress) == 0x1c);
static_assert(offsetof(BufferAllocation, companion) == 0x20);
static_assert(sizeof(BufferAllocation) == 0x44);
}  // namespace nfs::render
