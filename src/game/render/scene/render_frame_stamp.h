#pragma once

namespace nfs::render {

static_assert(sizeof(unsigned) == 4);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned renderFrameStamp __asm__("renderFrameStamp");
#endif

inline unsigned& RenderFrameStamp() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return renderFrameStamp;
#else
    return *reinterpret_cast<unsigned*>(0x00982b78u);
#endif
}

inline unsigned ReadRenderFrameStampVolatile() {
    return static_cast<const volatile unsigned&>(RenderFrameStamp());
}

}  // namespace nfs::render
