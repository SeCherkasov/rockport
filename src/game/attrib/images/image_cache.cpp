#include "game/attrib/images/image_cache.h"

#include "core/hash.h"
#include "game/attrib/images/image_cache_storage.h"

namespace nfs::attrib {
namespace {
BufferCacheNode* FindBufferNode(unsigned key) {
    BufferCacheNode* found = nullptr;
    kBufferCache->Find<BufferCacheTraits>(&found, &key);
    return found;
}
}  // namespace

ChunkImage** AttributeImageCache::Find(unsigned key) {
    ImageCacheNode* found = nullptr;
    kImageCache->Find<ImageCacheTraits>(&found, &key);
    return found != kImageCache->head ? &found->value.image : nullptr;
}

void AttributeImageCache::Publish(unsigned key, ChunkImage* image) {
    ImageCacheValue value{key, image};
    stl::InsertResult<ImageCacheValue> ignored{};
    kImageCache->InsertUnique<ImageCacheTraits>(&ignored, &value);
}

void AttributeImageCache::Unregister(const char* name) {
    unsigned key = HashString(name);
    ImageCacheNode* found = nullptr;
    kImageCache->Find<ImageCacheTraits>(&found, &key);
    if (found != kImageCache->head) {
        kImageCache->Erase<ImageCacheTraits>(&found, found);
    }
    // 6641f0 performs a second name hash and an unchecked buffer lookup.
    AttributeBufferCache::Unregister(name);
}

BufferCacheValue* AttributeBufferCache::Find(unsigned key) {
    BufferCacheNode* const found = FindBufferNode(key);
    return found != kBufferCache->head ? &found->value : nullptr;
}

bool AttributeBufferCache::Register(const char* name, void* data, unsigned size) {
    const unsigned key = HashString(name);
    if (FindBufferNode(key) != kBufferCache->head) {
        return false;
    }
    BufferCacheValue value{key, 0, data, size};
    stl::InsertResult<BufferCacheValue> ignored{};
    kBufferCache->InsertUnique<BufferCacheTraits>(&ignored, &value);
    return true;
}

void AttributeBufferCache::RegisterReference(const char* name, void* data, unsigned size) {
    BufferCacheValue value{HashString(name), 0, data, size};
    stl::InsertResult<BufferCacheValue> registered{};
    kBufferCache->InsertUnique<BufferCacheTraits>(&registered, &value);
    ++registered.node->value.ref_count;
}

void AttributeBufferCache::ReleaseReference(unsigned key) {
    // 65f4f0 intentionally uses the node even when lookup returns the sentinel.
    --FindBufferNode(key)->value.ref_count;
}

bool AttributeBufferCache::Unregister(const char* name) {
    return Unregister(HashString(name));
}

bool AttributeBufferCache::Unregister(unsigned key) {
    BufferCacheNode* found = FindBufferNode(key);
    // 663fc0/66471f test the reference word without an end-node guard.
    if (found->value.ref_count != 0) {
        return false;
    }
    kBufferCache->Erase<BufferCacheTraits>(&found, found);
    return true;
}
}  // namespace nfs::attrib
