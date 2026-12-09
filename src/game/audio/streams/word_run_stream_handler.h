#pragma once

#include <cstddef>
#include <cstdint>
#include "core/original.h"

namespace nfs::audio {

// Dispatch kind 0x2C: a finite word stream owning an A8 decoder.
struct __attribute__((may_alias)) WordRunStreamState {
    std::uintptr_t pullEntry;
    std::uintptr_t releaseEntry;
    unsigned unk_08[5];
    void* decoder;
    std::uintptr_t data;
    unsigned limit;
    unsigned position;
};
#if defined(__i386__)
static_assert(offsetof(WordRunStreamState, decoder) == 0x1c);
static_assert(offsetof(WordRunStreamState, position) == 0x28);
static_assert(sizeof(WordRunStreamState) == 0x2c);
#endif

class WordRunStreamHandler final {
public:
    static unsigned Setup(WordRunStreamState*, unsigned char* description);
    static int Pull(WordRunStreamState*, int wanted, unsigned unused, unsigned* output);
    static unsigned Position(WordRunStreamState*);
    static void* Release(WordRunStreamState*);
private:
    static unsigned SetupIncoming(volatile unsigned* incoming);
    static int PullIncoming(volatile unsigned* incoming);
};
} // namespace nfs::audio
