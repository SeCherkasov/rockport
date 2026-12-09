#pragma once

#include "core/original_data/copy.h"

namespace nfs::audio {

// 0x0083150B and 0x0083157D install the two distinct wrapper tables.
struct MessageBankAllocatorTables {
    char note[12];
    NfsCodePtr secondary[5];
    NfsCodePtr primary[3];
    unsigned unk_2c;
};
static_assert(offsetof(MessageBankAllocatorTables, secondary) == 0x0c);
static_assert(offsetof(MessageBankAllocatorTables, primary) == 0x20);
static_assert(sizeof(MessageBankAllocatorTables) == 0x30);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const MessageBankAllocatorTables messageBankAllocatorTables
    __asm__("messageBankAllocatorTables");
#endif

[[gnu::always_inline]] inline const MessageBankAllocatorTables& AllocatorTables() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return messageBankAllocatorTables;
#else
    return *reinterpret_cast<const MessageBankAllocatorTables*>(0x008c620cu);
#endif
}

}  // namespace nfs::audio
