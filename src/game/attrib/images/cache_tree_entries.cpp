#include "game/attrib/images/image_cache.h"
#include "game/attrib/images/image_cache_storage.h"

#include "core/hook.h"

namespace nfs::attrib {

int Initialise_886c90() {
    return AttributeImageCache::Initialize();
}

int Initialise_886cb0() {
    return AttributeBufferCache::Initialize();
}

void Bind_88e800() {
    AttributeImageCache::Shutdown();
}

void Bind_88e810() {
    AttributeBufferCache::Shutdown();
}

stl::NodeOf<ImageCacheTraits>** NFS_THISCALL ImageIterInc(
    stl::NodeOf<ImageCacheTraits>** iter) {
    stl::Inc<ImageCacheTraits>(iter);
    return iter;
}

stl::NodeOf<ImageCacheTraits>** NFS_THISCALL ImageIterDec(
    stl::NodeOf<ImageCacheTraits>** iter) {
    stl::Dec<ImageCacheTraits>(iter);
    return iter;
}

stl::NodeOf<BufferCacheTraits>** NFS_THISCALL BufferIterInc(
    stl::NodeOf<BufferCacheTraits>** iter) {
    stl::Inc<BufferCacheTraits>(iter);
    return iter;
}

stl::NodeOf<BufferCacheTraits>** NFS_THISCALL BufferIterDec(
    stl::NodeOf<BufferCacheTraits>** iter) {
    stl::Dec<BufferCacheTraits>(iter);
    return iter;
}

void NFS_THISCALL ImageCacheClear(stl::TreeOf<ImageCacheTraits>* self) {
    self->Clear<ImageCacheTraits>();
}

void NFS_THISCALL BufferCacheClear(stl::TreeOf<BufferCacheTraits>* self) {
    self->Clear<BufferCacheTraits>();
}

void** NFS_THISCALL BufferPostInc_65e260(void** self, void** out, int) {
    void* const old = *self;
    BufferCache::Next<BufferCacheTraits>(reinterpret_cast<BufferCacheNode**>(self));
    *out = old;
    return out;
}

void** NFS_THISCALL ImagePostInc_65e280(void** self, void** out, int) {
    void* const old = *self;
    ImageCache::Next<ImageCacheTraits>(reinterpret_cast<ImageCacheNode**>(self));
    *out = old;
    return out;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0065cb90, nfs::stl::Lrotate<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x0065cb90, nfs::stl::Lrotate<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x006552e0, nfs::stl::Rrotate<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x006552e0, nfs::stl::Rrotate<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x0065cd90, nfs::stl::Buynode<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x0065cd90, nfs::stl::Buynode<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x00655980, nfs::stl::Dec<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00655980, nfs::stl::Dec<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x00661e60, nfs::stl::Insert<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00661e60, nfs::stl::Insert<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x00663120, nfs::stl::TreeInsertUnique<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00663120, nfs::stl::TreeInsertUnique<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x0065ec00, nfs::stl::Find<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x0065ec00, nfs::stl::Find<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x0065e190, nfs::stl::BuynodeHead<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x0065e190, nfs::stl::BuynodeHead<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x006655c0, nfs::stl::ConstructDefault<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x006655c0, nfs::stl::ConstructDefault<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x0065cc10, nfs::stl::Lrotate<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x0065cc10, nfs::stl::Lrotate<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x00655450, nfs::stl::Rrotate<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00655450, nfs::stl::Rrotate<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x0065ce30, nfs::stl::Buynode<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x0065ce30, nfs::stl::Buynode<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x006558c0, nfs::stl::Dec<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x006558c0, nfs::stl::Dec<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x00662010, nfs::stl::Insert<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00662010, nfs::stl::Insert<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x006634b0, nfs::stl::TreeInsertUnique<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x006634b0, nfs::stl::TreeInsertUnique<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x0065ec70, nfs::stl::Find<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x0065ec70, nfs::stl::Find<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x0065e210, nfs::stl::BuynodeHead<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x0065e210, nfs::stl::BuynodeHead<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x00665630, nfs::stl::ConstructDefault<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00665630, nfs::stl::ConstructDefault<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x006552a0, nfs::stl::Min<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x006552a0, nfs::stl::Min<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x00655280, nfs::stl::Max<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00655280, nfs::stl::Max<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x006559e0, nfs::stl::Inc<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x006559e0, nfs::stl::Inc<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x0065d0a0, nfs::stl::EraseSubtree<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x0065d0a0, nfs::stl::EraseSubtree<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x006631e0, nfs::stl::Erase<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x006631e0, nfs::stl::Erase<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x00663a80, nfs::stl::EraseRange<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00663a80, nfs::stl::EraseRange<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x006655f0, nfs::stl::Tidy<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x006655f0, nfs::stl::Tidy<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x00655410, nfs::stl::Min<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00655410, nfs::stl::Min<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x006553f0, nfs::stl::Max<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x006553f0, nfs::stl::Max<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x00655920, nfs::stl::Inc<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00655920, nfs::stl::Inc<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x0065d120, nfs::stl::EraseSubtree<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x0065d120, nfs::stl::EraseSubtree<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x00663570, nfs::stl::Erase<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00663570, nfs::stl::Erase<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x00663b40, nfs::stl::EraseRange<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00663b40, nfs::stl::EraseRange<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x00665660, nfs::stl::Tidy<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00665660, nfs::stl::Tidy<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x00665000, nfs::stl::Tidy<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00665000, nfs::stl::Tidy<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x00665170, nfs::stl::Tidy<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00665170, nfs::stl::Tidy<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x00665280, nfs::stl::Tidy<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00665280, nfs::stl::Tidy<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x00665040, nfs::stl::Tidy<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00665040, nfs::stl::Tidy<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x006651b0, nfs::stl::Tidy<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x006651b0, nfs::stl::Tidy<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x006652c0, nfs::stl::Tidy<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x006652c0, nfs::stl::Tidy<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x0088e800, nfs::attrib::Bind_88e800);
NFS_DIAGNOSTIC_CODE(0x0088e800, nfs::attrib::Bind_88e800);
NFS_BIND_CODE(0x0088e810, nfs::attrib::Bind_88e810);
NFS_DIAGNOSTIC_CODE(0x0088e810, nfs::attrib::Bind_88e810);
NFS_BIND_CODE(0x0065cea0, nfs::attrib::BufferIterInc);
NFS_DIAGNOSTIC_CODE(0x0065cea0, nfs::attrib::BufferIterInc);
NFS_BIND_CODE(0x0065de30, nfs::attrib::BufferIterInc);
NFS_DIAGNOSTIC_CODE(0x0065de30, nfs::attrib::BufferIterInc);
NFS_BIND_CODE(0x0065ceb0, nfs::attrib::BufferIterDec);
NFS_DIAGNOSTIC_CODE(0x0065ceb0, nfs::attrib::BufferIterDec);
NFS_BIND_CODE(0x0065de40, nfs::attrib::BufferIterDec);
NFS_DIAGNOSTIC_CODE(0x0065de40, nfs::attrib::BufferIterDec);
NFS_BIND_CODE(0x0065cec0, nfs::attrib::ImageIterInc);
NFS_DIAGNOSTIC_CODE(0x0065cec0, nfs::attrib::ImageIterInc);
NFS_BIND_CODE(0x0065de50, nfs::attrib::ImageIterInc);
NFS_DIAGNOSTIC_CODE(0x0065de50, nfs::attrib::ImageIterInc);
NFS_BIND_CODE(0x0065ced0, nfs::attrib::ImageIterDec);
NFS_DIAGNOSTIC_CODE(0x0065ced0, nfs::attrib::ImageIterDec);
NFS_BIND_CODE(0x0065de60, nfs::attrib::ImageIterDec);
NFS_DIAGNOSTIC_CODE(0x0065de60, nfs::attrib::ImageIterDec);
NFS_BIND_CODE(0x0065e160, nfs::attrib::ImageCacheClear);
NFS_DIAGNOSTIC_CODE(0x0065e160, nfs::attrib::ImageCacheClear);
NFS_BIND_CODE(0x0065e1e0, nfs::attrib::BufferCacheClear);
NFS_DIAGNOSTIC_CODE(0x0065e1e0, nfs::attrib::BufferCacheClear);
NFS_BIND_CODE(0x0065eed0, nfs::stl::Init<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x0065eed0, nfs::stl::Init<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x0065ef10, nfs::stl::Init<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x0065ef10, nfs::stl::Init<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x0065fc30, nfs::stl::Construct<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x0065fc30, nfs::stl::Construct<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x0065fc60, nfs::stl::Construct<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x0065fc60, nfs::stl::Construct<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x006654f0, nfs::stl::ConstructDefault<nfs::attrib::ImageCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x006654f0, nfs::stl::ConstructDefault<nfs::attrib::ImageCacheTraits>);
NFS_BIND_CODE(0x00665520, nfs::stl::ConstructDefault<nfs::attrib::BufferCacheTraits>);
NFS_DIAGNOSTIC_CODE(0x00665520, nfs::stl::ConstructDefault<nfs::attrib::BufferCacheTraits>);
NFS_BIND_CODE(0x00886c90, nfs::attrib::Initialise_886c90);
NFS_DIAGNOSTIC_CODE(0x00886c90, nfs::attrib::Initialise_886c90);
NFS_BIND_CODE(0x00886cb0, nfs::attrib::Initialise_886cb0);
NFS_DIAGNOSTIC_CODE(0x00886cb0, nfs::attrib::Initialise_886cb0);
NFS_BIND_CODE(0x0065e260, nfs::attrib::BufferPostInc_65e260);
NFS_DIAGNOSTIC_CODE(0x0065e260, nfs::attrib::BufferPostInc_65e260);
NFS_BIND_CODE(0x0065e280, nfs::attrib::ImagePostInc_65e280);
NFS_DIAGNOSTIC_CODE(0x0065e280, nfs::attrib::ImagePostInc_65e280);
