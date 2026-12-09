#pragma once

#include <cstddef>

namespace nfs::render {

// Only the chunk header and the lookup field are known for tag 0x0003BD00.
struct __attribute__((may_alias)) KeyedRenderRecordChunk {
    unsigned volatile tag;
    unsigned volatile payloadBytes;
};

struct __attribute__((may_alias)) KeyedRenderRecord {
    unsigned char unk_00[0x14];
    const void* volatile key;
    unsigned char unk_18[8];
};

static_assert(sizeof(KeyedRenderRecordChunk) == 8);
static_assert(offsetof(KeyedRenderRecordChunk, payloadBytes) == 4);
static_assert(sizeof(KeyedRenderRecord) == 0x20);
static_assert(offsetof(KeyedRenderRecord, key) == 0x14);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern KeyedRenderRecord* volatile keyedRenderRecordsFirst __asm__("keyedRenderRecordsFirst");
extern int volatile keyedRenderRecordsCount __asm__("keyedRenderRecordsCount");
#endif

[[gnu::always_inline]] inline KeyedRenderRecord* volatile& KeyedRenderRecordsFirstSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return keyedRenderRecordsFirst;
#else
    return *reinterpret_cast<KeyedRenderRecord* volatile*>(0x00916058u);
#endif
}

[[gnu::always_inline]] inline int volatile& KeyedRenderRecordsCountSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return keyedRenderRecordsCount;
#else
    return *reinterpret_cast<int volatile*>(0x0091605cu);
#endif
}

// Owns the publication, not the record storage. Both chunk operations return
// full 0/1 tag acceptance; unloading does not test which chunk was published.
class KeyedRenderRecords {
public:
    static int LoadChunk(const KeyedRenderRecordChunk* chunk);
    static int UnloadChunk(const KeyedRenderRecordChunk* chunk);

    // Misses and nonpositive counts return the held table base, including null.
    static KeyedRenderRecord* FindOrFirst(const void* key);
};

}  // namespace nfs::render
