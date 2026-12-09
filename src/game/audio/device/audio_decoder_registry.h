#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
// The codec tables use cdecl DWORD arguments. Decode/control payload roles
// vary by codec, so their untyped payload words remain explicit.
struct __attribute__((may_alias)) AudioDecoderFunctions {
    void* (*create)(int parameter);
    unsigned unk_04;
    int (*prepare)(void* instance, void* output, void* input, unsigned samples);
    int (*decode)(void* instance, unsigned first, unsigned second, unsigned third);
    int (*flush)(void* instance);
    int (*control)(void* instance, unsigned key, unsigned value);
};
struct __attribute__((may_alias)) AudioDecoderRecord {
    unsigned key;
    const AudioDecoderFunctions* functions;
    void* instance;
};
static_assert(sizeof(AudioDecoderFunctions) == 0x18);
static_assert(offsetof(AudioDecoderFunctions, decode) == 0x0c);
static_assert(offsetof(AudioDecoderFunctions, control) == 0x14);
static_assert(sizeof(AudioDecoderRecord) == 0x0c);
static_assert(offsetof(AudioDecoderRecord, functions) == 4);
static_assert(offsetof(AudioDecoderRecord, instance) == 8);

class AudioDecoderRegistry final {
public:
    static AudioDecoderRecord* Current();
    static void Register(unsigned key, const AudioDecoderFunctions* functions);
    static int Select(unsigned key, int parameter);
    static int Prepare(void* output, void* input, unsigned samples);
    static int Decode(unsigned first, unsigned second, unsigned third);
    static int Flush();
    static int Control(unsigned key, unsigned value);
    static int Feed(void* channels, unsigned second, unsigned third,
                    int channel, unsigned mask);
private:
    static void RegisterIncoming(const volatile unsigned* input);
};
} // namespace nfs::audio
