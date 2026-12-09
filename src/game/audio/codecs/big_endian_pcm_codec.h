#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
// The LPCM table owns an eight-byte instance; sample methods use signed counts.
struct __attribute__((may_alias)) BigEndianPcmInstance {
    unsigned functions;
    int parameter;
};
static_assert(sizeof(BigEndianPcmInstance) == 8);
static_assert(offsetof(BigEndianPcmInstance, parameter) == 4);

class BigEndianPcmCodec final {
public:
    static void* Create(int parameter);
    static int WriteSamples(void* instance, unsigned char* output,
                            const unsigned char* input, int samples);
    static int AccumulateSamples(void* instance, unsigned* sums,
                                 const unsigned char* input, int samples);
private:
    static void* CreateIncoming(const volatile int* parameter);
};
} // namespace nfs::audio
