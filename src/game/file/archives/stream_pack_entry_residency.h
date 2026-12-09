#pragma once

#include "core/original.h"

namespace nfs::file {

struct StreamEntryReleaseArguments;

class StreamPackEntryResidency final {
public:
    static void NFS_THISCALL UnloadResidentData(void* self, void* pack,
                                               void* entry);
    static void NFS_THISCALL ReleaseReference(void* self, unsigned key,
                                             void* pack);
    // Native compatibility reply: the last signed count read from the batch
    // argument cell, not a success flag or number of references released.
    static int NFS_THISCALL ReleaseReferences(void* self, const unsigned* keys,
                                             int count);
    // Canonical native entry borrows its actual keys/count stack cells.
    // Keep this distinct from ReleaseReferences, which snapshots C++ inputs.
    __attribute__((naked, noinline)) static int NFS_THISCALL ReleaseReferencesNative(
        void* self, const unsigned* keys, int count);
    // The fixed-loader batch operations preserve the same count reply.
    static int ReleaseSolidReferences(const unsigned* keys, int count);
    static int ReleaseTextureReferences(const unsigned* keys, int count);
    static void NFS_THISCALL ReleasePackEntries(void* self, const char* name);
    // For consumers that discard the native operation's EAX residue. This
    // does not replace the raw native relay at 0x005033c0.
    static void ReleaseTexturePackEntries(const char* name);

private:
    __attribute__((used, noinline, noipa, force_align_arg_pointer))
    static int ReleaseReferencesEntry(void* self,
                                       StreamEntryReleaseArguments* arguments);
    static int ReleaseReferencesBorrowed(void* self,
                                         StreamEntryReleaseArguments& arguments);
};

}  // namespace nfs::file
