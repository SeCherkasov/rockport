#pragma once

#include <cstddef>

namespace nfs::containers { struct RingLinks; }

namespace nfs::file {

// Borrowed transfer records are linked here until a pack binds their data.
class TextureTransferRing {
public:
    static containers::RingLinks& Head() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return head_;
#else
        return *reinterpret_cast<containers::RingLinks*>(0x0091c178u);
#endif
    }
    static void* Find(unsigned key);

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static containers::RingLinks head_;
#endif
};

struct __attribute__((may_alias)) TexturePackChunkPrefix {
    unsigned volatile tag;
    unsigned volatile payloadBytes;
};
static_assert(sizeof(TexturePackChunkPrefix) == 8);
static_assert(offsetof(TexturePackChunkPrefix, payloadBytes) == 4);

struct TexturePackLoadArguments;

// Loads the three texture chunk forms accepted by 0x00507B50. Storage and
// construction belong to the existing providers; this owner publishes and
// associates their borrowed records. The reply is full 0/1 tag acceptance.
class TexturePackChunkLoader {
public:
    static int Load(TexturePackChunkPrefix* chunk);
    // Unloads the same accepted chunk forms. Header and animation storage
    // remain owned by their existing providers; the reply is tag acceptance.
    static int Unload(TexturePackChunkPrefix* chunk);

private:
    friend struct TexturePackChunkLoaderEntries;
    // The animation arm reuses the incoming chunk cell for the frame pointer,
    // then reads that cell again after allocation (0x00507C7A/0x00507CA7).
    static int LoadBorrowed(TexturePackLoadArguments& arguments)
        __attribute__((noinline, noipa));
};

}  // namespace nfs::file
