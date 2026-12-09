#pragma once

namespace nfs::attrib {
struct ChunkImage;
struct BufferCacheValue;

// Cache entries own their nodes. Registered byte spans and images are borrowed.
class AttributeImageCache {
public:
    static int Initialize();
    static void Shutdown();
    // A nonnull slot can itself contain a null image; that is still a cache hit.
    static ChunkImage** Find(unsigned key);
    static void Publish(unsigned key, ChunkImage* image);
    static void Unregister(const char* name);
};

class AttributeBufferCache {
public:
    static int Initialize();
    static void Shutdown();
    static BufferCacheValue* Find(unsigned key);
    static bool Register(const char* name, void* data, unsigned size);
    static void RegisterReference(const char* name, void* data, unsigned size);
    static void ReleaseReference(unsigned key);
    static bool Unregister(const char* name);
    static bool Unregister(unsigned key);
};
}  // namespace nfs::attrib
