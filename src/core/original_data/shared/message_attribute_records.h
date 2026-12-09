#pragma once

#include <cstddef>

namespace nfs::shared {

// The comparison record spans the message sequence counter and two attribute
// image dispatch entries. Callers use individual fields.
struct MessageAttributeRecords {
    unsigned messageSequence;
    unsigned unk_04[2];
    const void* attributeBufferEntry;
    const void* attributeImageEntry;
    const void* unk_14;
};
static_assert(offsetof(MessageAttributeRecords, attributeBufferEntry) == 0x0c);
static_assert(offsetof(MessageAttributeRecords, attributeImageEntry) == 0x10);
static_assert(offsetof(MessageAttributeRecords, unk_14) == 0x14);
static_assert(sizeof(MessageAttributeRecords) == 0x18);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern MessageAttributeRecords messageAttributeRecords __asm__("messageAttributeRecords");
#endif

inline MessageAttributeRecords& MessageAndAttributeRecords() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return messageAttributeRecords;
#else
    return *reinterpret_cast<MessageAttributeRecords*>(0x008f831cu);
#endif
}

}  // namespace nfs::shared
