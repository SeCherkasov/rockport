#pragma once

#include "core/original.h"
#include "game/file/legacy/streamingrequestslot.h"

namespace nfs::file {

struct StreamEntryRequestArguments;

// Owns request-slot setup and the temporary, sorted submission worklist.
// Completion of posted reads remains with the existing loader callbacks.
// Current runtime policy aborts invalid/exhausted/failed allocations and
// releases callback-free idle slots; these gates differ from the native body.
class StreamEntryRequests final {
public:
    static void InitializeSolids();
    static void NFS_THISCALL Load(void* loader, const unsigned* keys, int count,
                                  StreamingSlotDoneFn* done, void* context, int flag)
        __attribute__((naked));
    static void NFS_THISCALL LoadOne(void* loader, unsigned key,
                                     StreamingSlotDoneFn* done, void* context, int flag)
        __attribute__((naked));
    static void LoadSolids(const unsigned* keys, int count, StreamingSlotDoneFn* done,
                           void* context, int flag);
    static void LoadTextures(const unsigned* keys, int count, StreamingSlotDoneFn* done,
                             void* context, int flag);

private:
    static void Initialize();
    static void LoadEntry(void* loader, StreamEntryRequestArguments* arguments)
        __attribute__((noipa));
};

}  // namespace nfs::file
