#pragma once

#include <cstddef>

namespace nfs::sim {
struct SimTask;

// Private registration boundary: the physical entry borrows all five original
// caller cells, including the level cell that normalization overwrites.
struct __attribute__((may_alias)) SystemTaskArguments {
    const unsigned* volatile key;
    volatile unsigned levelBits;
    volatile unsigned receiver;
    volatile unsigned rateBits;
    volatile unsigned flags;
};
struct SystemTaskReply {
    unsigned ecx;
    unsigned edx;
};
struct SystemTaskConstructionWords {
    unsigned priority;
    unsigned level;
    unsigned receiver;
    unsigned rate;
    unsigned flags;
};
static_assert(sizeof(SystemTaskArguments) == 20);
static_assert(offsetof(SystemTaskArguments, key) == 0);
static_assert(offsetof(SystemTaskArguments, levelBits) == 4);
static_assert(offsetof(SystemTaskArguments, receiver) == 8);
static_assert(offsetof(SystemTaskArguments, rateBits) == 12);
static_assert(offsetof(SystemTaskArguments, flags) == 16);
static_assert(sizeof(SystemTaskReply) == 8);
static_assert(offsetof(SystemTaskReply, edx) == 4);
static_assert(sizeof(SystemTaskConstructionWords) == 20);
static_assert(offsetof(SystemTaskConstructionWords, level) == 4);
static_assert(offsetof(SystemTaskConstructionWords, receiver) == 8);
static_assert(offsetof(SystemTaskConstructionWords, rate) == 12);
static_assert(offsetof(SystemTaskConstructionWords, flags) == 16);

// Marshal raw words without evaluating float parameters; retain ECX/EDX from
// the accepted constructor as well as its full EAX result.
SimTask* ConstructSystemTaskWords(void* storage, const SystemTaskConstructionWords* words,
                                 SystemTaskReply* reply);
}  // namespace nfs::sim
