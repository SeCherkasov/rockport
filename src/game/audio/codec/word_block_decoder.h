#pragma once

#include "core/original.h"
#include <cstddef>
#include <cstdint>

namespace nfs::audio {

// A decoder window contains 28 sample words. The selected block step writes
// through output and mutates request; the handlers own the 0xa8-byte storage.
struct __attribute__((may_alias)) WordBlockDecoder {
    using BlockStep = void(void* request);
    BlockStep* step;
    unsigned windowRemaining;
    unsigned remaining;
    unsigned encodedBytes;
    std::uintptr_t windowCursor;
    unsigned unk_14[4];
    unsigned staging[28];
    unsigned request;
    unsigned history[2];
    std::uintptr_t source;
    std::uintptr_t output;

    static WordBlockDecoder* NFS_THISCALL Reset(void* decoder);
    static int NFS_THISCALL Attach(void* decoder, void* source,
                                   unsigned bytes, unsigned samples);
    static int NFS_THISCALL Pull(void* decoder, unsigned** destination, int wanted);
    static void* NFS_THISCALL Snapshot(void* decoder, void* destination);
    static unsigned NFS_THISCALL Restore(void* decoder, const unsigned* source);

private:
    static int AttachIncoming(WordBlockDecoder*, volatile unsigned* incoming);
    static int PullIncoming(WordBlockDecoder*, volatile unsigned* incoming);
    unsigned DrainWindow(unsigned allowed);
    unsigned DecodeWhole(volatile unsigned* incoming, unsigned allowed);
    unsigned DecodeTail(volatile unsigned* incoming, unsigned wanted);
    void RunBlock();
};
#if defined(__i386__)
static_assert(offsetof(WordBlockDecoder, staging) == 0x24);
static_assert(offsetof(WordBlockDecoder, request) == 0x94);
static_assert(offsetof(WordBlockDecoder, history) == 0x98);
static_assert(offsetof(WordBlockDecoder, output) == 0xa4);
static_assert(sizeof(WordBlockDecoder) == 0xa8);
#endif

} // namespace nfs::audio
