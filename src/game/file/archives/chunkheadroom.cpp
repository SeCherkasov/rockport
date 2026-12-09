#include "game/file/archives/stream_pack_registry.h"

namespace nfs::file {

// Kept for the existing car-loading caller. The bound implementation lives
// with the stream-pack registry owner.
unsigned NFS_THISCALL eStreamPackLoader_TestLoadStreamingEntry(
    void* self, const unsigned* keys, int count, unsigned pool, unsigned report) {
    return StreamPackRegistry::EstimateMemory(self, keys, count, pool, report);
}

}  // namespace nfs::file
