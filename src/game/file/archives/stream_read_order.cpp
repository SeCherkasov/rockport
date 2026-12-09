#include "game/file/archives/stream_read_order.h"
#include "core/hook.h"
#include <cstddef>

namespace nfs::file {
namespace {

// Both streaming worklists store the pack pointer and a cached source offset
// in these words. Compare the numeric address without dereferencing the pack.
struct __attribute__((may_alias)) ReadOrderWords {
    unsigned links[2];
    unsigned packAddress;
    unsigned recordAddress;
    unsigned sourceOffset;
};
static_assert(sizeof(ReadOrderWords) == 0x14);
static_assert(offsetof(ReadOrderWords, packAddress) == 0x08);
static_assert(offsetof(ReadOrderWords, sourceOffset) == 0x10);

}  // namespace

int StreamReadOrder::InOrder(void* earlier, void* later) {
    const auto& left = *static_cast<const volatile ReadOrderWords*>(earlier);
    const auto& right = *static_cast<const volatile ReadOrderWords*>(later);
    unsigned laterPack = right.packAddress;
    asm volatile("" : "+r"(laterPack) :: "memory");
    const unsigned earlierPack = left.packAddress;
    if (laterPack < earlierPack) return 0;
    if (laterPack != earlierPack) return 1;

    unsigned laterOffset = right.sourceOffset;
    asm volatile("" : "+r"(laterOffset) :: "memory");
    const unsigned earlierOffset = left.sourceOffset;
    return laterOffset >= earlierOffset ? 1 : 0;
}

}  // namespace nfs::file

NFS_BIND_CODE(0x004fb4f0, nfs::file::StreamReadOrder::InOrder);
NFS_DIAGNOSTIC_CODE(0x004fb4f0, nfs::file::StreamReadOrder::InOrder);
