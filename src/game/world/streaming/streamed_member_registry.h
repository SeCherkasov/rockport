#pragma once

#include "core/original.h"

namespace nfs::world {
struct StreamedMember;
struct StreamedQueryNode;
struct __attribute__((may_alias)) StreamedMemberArguments {
    int bucket;
    const unsigned* origin;
    unsigned distanceBits;
    unsigned unk_4c, unk_64, unk_6c, unk_70, unk_74, unk_78, unk_50, unk_94;
};
struct __attribute__((may_alias)) StreamedSphereArguments {
    unsigned pointBits;
    int index;
};

// Member buckets, keyed references and query nodes have distinct pool ownership.
class StreamedMemberRegistry {
public:
    // Chunk members are borrowed from the packed block, not allocated by the registry.
    static unsigned LoadChunk(void* chunk);
    static unsigned UnloadChunk(void* chunk);
    static StreamedMember* Create(volatile StreamedMemberArguments& incoming);
    static unsigned Retain(void* key, void* value);
    static void ReleaseReference(void* key);
    static StreamedQueryNode* Acquire(void* volatile& actualOwner);
    static void Release(StreamedQueryNode* node);
    static void* Collect(volatile StreamedSphereArguments& incoming);
    static void DestroyOwnedNode(void* node);
    static void ClearOwnedNodes();
};

StreamedMember* CreateStreamedMember(int bucket, const unsigned* origin,
    unsigned distanceBits, unsigned unk4c, unsigned unk64, unsigned unk6c,
    unsigned unk70, unsigned unk74, unsigned unk78, unsigned unk50, unsigned unk94);
StreamedQueryNode* AcquireStreamedQueryNode(void* owner);
void* CollectStreamedSpheres(const float* point, int index);
}  // namespace nfs::world
