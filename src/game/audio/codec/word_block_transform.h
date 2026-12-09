#pragma once

#include "core/original.h"
#include <cstddef>
#include <cstdint>

namespace nfs::audio {

// This view starts at WordBlockDecoder::request, not at its allocation base.
// Each packed block consumes 28 requested samples and carries two predictors.
struct __attribute__((may_alias)) WordBlockTransform {
    unsigned remaining;
    unsigned last;
    unsigned previous;
    std::uintptr_t source;
    std::uintptr_t output;

    static void ReadLiteral(void* request);
    __attribute__((target("sse"))) static void DecodeSingle(void* request);
    static void DecodeWide(void* request);

private:
    static void ReadLiteralIncoming(volatile unsigned* incoming);
    static void DecodeWideIncoming(volatile unsigned* incoming);
    void SeedOutput(unsigned& cursor, unsigned& destination);
    void DecodeWideBlock(unsigned& cursor, unsigned& destination);
};
#if defined(__i386__)
static_assert(offsetof(WordBlockTransform, last) == 4);
static_assert(offsetof(WordBlockTransform, source) == 0x0c);
static_assert(offsetof(WordBlockTransform, output) == 0x10);
static_assert(sizeof(WordBlockTransform) == 0x14);
#endif

} // namespace nfs::audio
