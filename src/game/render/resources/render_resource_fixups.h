#pragma once

namespace nfs::render {

struct RenderResourceFixups {
    static inline unsigned& ObjectPackagesDirty();
    static inline unsigned& TextureBindingsDirty();
};

namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned renderObjectPackagesDirty __asm__("renderObjectPackagesDirty");
extern unsigned renderTextureBindingsDirty __asm__("renderTextureBindingsDirty");
#endif
}  // namespace detail

static_assert(sizeof(unsigned) == 4);

inline unsigned& RenderResourceFixups::ObjectPackagesDirty() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::renderObjectPackagesDirty;
#else
    return *reinterpret_cast<unsigned*>(0x00915fe0u);
#endif
}

inline unsigned& RenderResourceFixups::TextureBindingsDirty() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::renderTextureBindingsDirty;
#else
    return *reinterpret_cast<unsigned*>(0x00915fe4u);
#endif
}

}  // namespace nfs::render
