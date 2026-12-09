#pragma once

#include <cstddef>

namespace nfs::memory {
using BlockReferenceWord = unsigned __attribute__((may_alias));

// Known handle prefix only. The payload begins with its reference word;
// the deleting protocol returns the containing handle to the 16-byte bucket.
struct __attribute__((may_alias)) RefCountedBlock {
    BlockReferenceWord* volatile block;

    void Release();
    RefCountedBlock* DestroyIncoming(const volatile unsigned char* flags);
};
static_assert(offsetof(RefCountedBlock, block) == 0);
static_assert(sizeof(RefCountedBlock) == 4);

}  // namespace nfs::memory
