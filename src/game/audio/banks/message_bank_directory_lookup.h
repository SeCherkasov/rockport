#pragma once
#include "core/original.h"

namespace nfs::audio {

// Resolve a name/tag pair against resident directories, preferring the named
// registry before falling back to all registries. The result is 0 or -5.
class MessageBankDirectoryLookup {
public:
    // Cached entry+identity pair; both original cdecl2 entries ignore word two.
    static int CheckEntryHandle(void* handle, unsigned unused);
    static int CheckWatchedHandle(void* handle);
    static int NFS_THISCALL FindFunctionLocked(void* output, const void* descriptor);
    static int NFS_THISCALL FindFunction(void* output, const void* descriptor);
    static int NFS_THISCALL FindRecord(void* output, const void* descriptor);
    static int NFS_THISCALL FindExtendedRecord(void* output, const void* descriptor);

    // Original cdecl5 entries: the third word becomes the current table base.
    static int LookupCompact(void*, const void*, unsigned, unsigned, unsigned);
    static int LookupAlternate(void*, const void*, unsigned, unsigned, unsigned);
    static int LookupExtended(void*, const void*, unsigned, unsigned, unsigned);

    typedef unsigned LockedWord __attribute__((may_alias));
    static int FunctionLockedIncoming(void* output, volatile LockedWord* input);
    struct Incoming;
    static int CompactIncoming(volatile Incoming& input);
    static int ExtendedIncoming(volatile Incoming& input);
};

} // namespace nfs::audio
