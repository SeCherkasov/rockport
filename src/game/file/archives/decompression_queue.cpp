#include "game/message/sequencer/event_client_decompression_storage.h"
#include "game/file/archives/decompression_queue.h"
#include "game/file/archives/resource_decompression.h"
#include <cstddef>
#include "game/time/clock.h"
#include "core/hook.h"
#include "core/opaque.h"

namespace nfs::file {
constinit ResourceDecompressionQueue::Cursors ResourceDecompressionQueue::cursors_{};

namespace {
struct PendingDecompression {
    unsigned char unk_00[8];
    void* packed;
    unsigned char unk_0c[8];
    void* output;
    unsigned char unk_18[0x10];
    int bytes;
    unsigned char unk_2c[0x14];
    unsigned state;
};
static_assert(offsetof(PendingDecompression, output) == 0x14);
static_assert(offsetof(PendingDecompression, bytes) == 0x28);
static_assert(offsetof(PendingDecompression, state) == 0x40);
}
void ResourceDecompressionQueue::Drain() {
    // Keep the cursor addresses opaque to preserve their reloads around Decode.
    const auto read = []() -> int& { return *Opaque(&ReadCursor()); };
    const auto write = []() -> int& { return *Opaque(&WriteCursor()); };
    while (read() < write()) {
        const int slot = read() % 32;
        unsigned* const entries = Opaque(message::DecompressionRingWords());
        unsigned& entry = entries[slot];
        auto* const request = reinterpret_cast<PendingDecompression*>(entry);
        (void)time::ReadTicker();
        ResourceDecompressor::Decode(static_cast<unsigned char*>(request->packed), request->bytes);
        request->state = 2;
        entry = 0;
        read() = static_cast<int>(static_cast<unsigned>(read()) + 1u);
    }
}
void Drain_65d5c0() { ResourceDecompressionQueue::Drain(); }
}
NFS_BIND_CODE(0x0065d5c0, nfs::file::Drain_65d5c0);
NFS_DIAGNOSTIC_CODE(0x0065d5c0, nfs::file::Drain_65d5c0);
