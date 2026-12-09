#pragma once
#include "core/original.h"
namespace nfs::audio {
struct MessageBankResolvedSlot;

// Byte histories and the per-record runs stored in a message-bank work block.
class MessageBankRunHistory final {
public:
    static int NFS_REGPARM3 Pick(void* header, int unusedEdx, int unusedEcx,
        void* probe, MessageBankResolvedSlot* entries, int limit);
    static int Settle(void* header, MessageBankResolvedSlot* entries, int limit);
    static int PickOne(MessageBankResolvedSlot* entry);
    static int Advance(void* header, MessageBankResolvedSlot* entries);
    static int Append(void* block, unsigned value);
    static void Shuffle(void* header, void* block);
    static int NFS_REGPARM3 AppendEntry(int, void*, int, unsigned);
    static void NFS_REGPARM3 ShuffleEntry(void*, int, int, void*);
private:
    typedef unsigned Word __attribute__((may_alias));
    static int AppendIncoming(void* block, volatile unsigned char* value);
    static void ShuffleIncoming(void* header, volatile Word* block);
};
} // namespace nfs::audio
