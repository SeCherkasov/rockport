#include "game/attrib/images/image_cache.h"

#include "core/original.h"
#include "game/attrib/images/image_cache_storage.h"
#include "game/runtime/exit_registry.h"

namespace nfs::attrib {

int AttributeImageCache::Initialize() {
    kImageCache->Initialize<ImageCacheTraits>();
    // Keep the registered callback identity, including the original 0/-1 reply.
    return runtime::ExitRegistry::Register(CodeAddress<void*>(0x0088e800u))
        != nullptr ? 0 : -1;
}

void AttributeImageCache::Shutdown() {
    kImageCache->Release<ImageCacheTraits>();
}

int AttributeBufferCache::Initialize() {
    kBufferCache->Initialize<BufferCacheTraits>();
    return runtime::ExitRegistry::Register(CodeAddress<void*>(0x0088e810u))
        != nullptr ? 0 : -1;
}

void AttributeBufferCache::Shutdown() {
    kBufferCache->Release<BufferCacheTraits>();
}

}  // namespace nfs::attrib
