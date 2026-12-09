#pragma once

#include <cstddef>

namespace nfs::anim {
struct SkeletonEntries;
class SkeletonRegistry;

// Pool record and on-disk references retain the retail 32-bit layout.
struct __attribute__((may_alias)) CAnimSkeleton {
    CAnimSkeleton* volatile next;
    CAnimSkeleton* volatile previous;
    volatile unsigned resolved;
    void* volatile chunk;
    const char* volatile name;
    volatile unsigned nameHash;
    volatile unsigned loadRequested;
    void* volatile loader;
    volatile unsigned payloadSize;
    void* volatile asset;

    CAnimSkeleton* Initialize();
    int LoadPayload(void* payload, unsigned size);
    void Resolve();
    void Cleanup();
    CAnimSkeleton* Delete(unsigned flags);

private:
    friend struct SkeletonEntries;
    int LoadPayloadArguments(const volatile unsigned* words);
    CAnimSkeleton* DeleteArgument(const volatile unsigned& word);
};
static_assert(sizeof(CAnimSkeleton) == 0x28);
static_assert(offsetof(CAnimSkeleton, chunk) == 0xc);
static_assert(offsetof(CAnimSkeleton, name) == 0x10);
static_assert(offsetof(CAnimSkeleton, loader) == 0x1c);
static_assert(offsetof(CAnimSkeleton, asset) == 0x24);

class SkeletonRegistry {
public:
    static CAnimSkeleton* Allocate();
    static void Release(CAnimSkeleton* skeleton);
    static CAnimSkeleton* Find(unsigned nameHash);
    static int Load(void* chunk);
    static int Unload(void* chunk);
    static void Clear(CAnimSkeleton* ring);

private:
    friend struct SkeletonEntries;
    static CAnimSkeleton* FindArgument(const volatile unsigned& nameHash);
    static int UnloadArgument(const volatile unsigned& chunk);
};
}  // namespace nfs::anim
