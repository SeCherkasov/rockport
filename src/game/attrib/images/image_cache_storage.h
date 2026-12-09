#pragma once

#include "game/attrib/images/chunk_image.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/trees/tree.h"
#include "game/attrib/original_data/objects.h"

namespace nfs::attrib {

struct ImageCacheValue {
    unsigned    key;    // +0x00  hash of the file name
    ChunkImage* image;  // +0x04
};

// The buffer cache, at 0x00925AEC. Sixteen bytes: the key, a reference count
// of its own, and the span. This one does count, because the bytes outlive the
// image that brought them — a ".bin" registered by one file is bound as an
// import by another — and 0x00663FC0 erases the entry only once the count is
// back to zero.
//
// The map frees the node and nothing else: the span itself belongs to whoever
// registered it.
struct BufferCacheValue {
    unsigned key;        // +0x00  hash of the file name
    unsigned ref_count;  // +0x04
    void*    data;       // +0x08
    unsigned size;       // +0x0c
};

static_assert(sizeof(ImageCacheValue) == 8);
static_assert(sizeof(BufferCacheValue) == 16);
static_assert(sizeof(stl::TreeNode<ImageCacheValue>) == 0x18);
static_assert(sizeof(stl::TreeNode<BufferCacheValue>) == 0x20);
static_assert(offsetof(stl::TreeNode<ImageCacheValue>, color) == 0x14);
static_assert(offsetof(stl::TreeNode<BufferCacheValue>, color) == 0x1c);

// Both trees allocate exactly as the database's does — the small-block pool,
// the "STL" tag — and both answer an overflow the same way. Neither can reach
// it: the image cache would need 0x1FFFFFFE entries and the buffer cache
// 0x0FFFFFFE, and each entry costs a node.
struct ImageCacheTraits {
    using Value = ImageCacheValue;
    static void* Allocate(unsigned size) {
        return memory::PoolAlloc(size, memory::kStlTag);
    }
    static void Free(void* block, unsigned size) {
        memory::PoolFree(block, size, memory::kStlTag);
    }
    // Nothing to take down: see the note beside the call in tree.h.
    static void Destroy(Value*) {}
    static void TooLong() { stl::ReportTooLong(); }
};

struct BufferCacheTraits {
    using Value = BufferCacheValue;
    static void* Allocate(unsigned size) {
        return memory::PoolAlloc(size, memory::kStlTag);
    }
    static void Free(void* block, unsigned size) {
        memory::PoolFree(block, size, memory::kStlTag);
    }
    // Nothing to take down: see the note beside the call in tree.h.
    static void Destroy(Value*) {}
    static void TooLong() { stl::ReportTooLong(); }
};

using ImageCache = stl::Tree<ImageCacheValue>;
using BufferCache = stl::Tree<BufferCacheValue>;
using ImageCacheNode = stl::TreeNode<ImageCacheValue>;
using BufferCacheNode = stl::TreeNode<BufferCacheValue>;

inline auto* const kImageCache = reinterpret_cast<ImageCache*>(NFS_AT_INT(bss_009259C0));
inline auto* const kBufferCache = reinterpret_cast<BufferCache*>(NFS_AT_INT(bss_00925AEC));

}  // namespace nfs::attrib
