#pragma once
#include <cstdint>
#include <cstddef>
namespace nfs::audio {
// Pointer-bearing runtime description, corresponding to the original stream
// handler's description; encoded buffers and numerical sample counts are real.
struct WordStreamDescription {
    const void* data;
    const void* multiData;
    unsigned unknown_08;
    unsigned samples;
    unsigned loopStart;
    unsigned loopEnd;
    unsigned unknown_18;
    int identifier;
    unsigned unknown_20;
    int mode;
    std::uintptr_t positionEntry;
};
#if defined(__i386__)
static_assert(offsetof(WordStreamDescription, samples) == 0x0c);
static_assert(offsetof(WordStreamDescription, loopStart) == 0x10);
static_assert(offsetof(WordStreamDescription, mode) == 0x24);
static_assert(offsetof(WordStreamDescription, positionEntry) == 0x28);
static_assert(sizeof(WordStreamDescription) == 0x2c);
#endif
struct WordStreamServices {
    void* context;
    void* (*allocate)(void*, unsigned);
    void* (*release)(void*, void*);
    void (*zero)(void*, void*, int);
    int (*linkedOrSelf)(void*, int);
    int (*findChannel)(void*, int);
    int (*positionInParent)(void*, int);
    const void* (*take)(void*, int channel, int entry, int* length, int* flag);
    void (*refund)(void*, int channel, int entry, int amount);
};
void SetWordStreamServices(const WordStreamServices&);
#if defined(__i386__)
WordStreamServices OriginalWordStreamServices();
#endif
}
