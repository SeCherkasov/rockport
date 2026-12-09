#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::file {

// 0x00508560 selects a 0x10-byte request slot, writes the loader at +0xC,
// callbacks at +4/+8 and flag/busy bytes at +0/+1; it reads the WORD at +2.
// StreamEntryRequests owns setup and submission. Posted-read completion stays
// with the existing loader; outstanding is a physical WORD, not a busy count.
using StreamingSlotDoneFn = void(void*);
struct __attribute__((may_alias)) StreamingRequestSlot {
    uint8_t flag;
    uint8_t busy;
    uint16_t outstanding;
    StreamingSlotDoneFn* done;
    void* context;
    void* owner;
};
static_assert(sizeof(StreamingRequestSlot) == 0x10);
static_assert(offsetof(StreamingRequestSlot, flag) == 0x0);
static_assert(offsetof(StreamingRequestSlot, busy) == 0x1);
static_assert(offsetof(StreamingRequestSlot, outstanding) == 0x2);
static_assert(offsetof(StreamingRequestSlot, done) == 0x4);
static_assert(offsetof(StreamingRequestSlot, context) == 0x8);
static_assert(offsetof(StreamingRequestSlot, owner) == 0xC);

}  // namespace nfs::file
