#pragma once

#include "core/original.h"
#include "game/file/legacy/streampack.h"
#include "game/file/legacy/streamingrequestslot.h"

namespace nfs::file {

struct StreamEntryCompletionArguments;

// Owns a posted entry read, optional unpacking, delivery and request credits.
// Pack storage and final retirement remain with their existing providers.
// Existing abort/bounded-decode rules are runtime policy, not native claims.
class StreamEntryTransfer final {
public:
    static void NFS_THISCALL Begin(void* loader, StreamingRequestSlot* request,
                                   StreamPackPrefix* pack, StreamEntryPrefix* entry);
    // The compatibility callback borrows its original three argument cells:
    // lookup/delivery may change the later verdict or request reads.
    // Neither void operation promises a full-register EAX result.
    static void Complete(StreamEntryPrefix* entry, int verdict,
                         StreamingRequestSlot* request) __attribute__((naked, noinline));

private:
    static void CompleteEntry(StreamEntryCompletionArguments* arguments)
        __attribute__((noinline, noipa));
};

}  // namespace nfs::file
