#pragma once
#include "core/original.h"

#include <cstddef>

namespace nfs::anim {
struct ChannelInterfaceEntries;

// Only the record's leading kind word is described here, not its full extent.
struct __attribute__((may_alias)) AnimationChannelRecord {
    unsigned short volatile kind;

    void* CopyKind(void* output);
    static void* NFS_THISCALL CopyKindFromStack(AnimationChannelRecord*, void* output);
    void* GetInterface();
};

struct __attribute__((may_alias)) AnimationChannelBank {
    unsigned char unknown00[0x10];
    AnimationChannelRecord** volatile records;

    void* GetInterface(unsigned index);

private:
    friend struct ChannelInterfaceEntries;
    void* GetInterfaceArgument(const volatile unsigned& index, unsigned& capturedIndex);
};
static_assert(offsetof(AnimationChannelRecord, kind) == 0);
static_assert(offsetof(AnimationChannelBank, records) == 0x10);
}  // namespace nfs::anim
