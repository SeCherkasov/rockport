#pragma once

#include "game/render/passes/fullscreen_pass_renderer.h"

namespace nfs::render {

class SurfaceFilterKernels final {
public:
    using FourTaps = FullscreenTap[4];

    static const FullscreenTap& Copy() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return copy_;
#else
        return *reinterpret_cast<const FullscreenTap*>(0x008f94f4u);
#endif
    }

    static const FourTaps& VerticalBlur() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return verticalBlur_;
#else
        return *reinterpret_cast<const FourTaps*>(0x008f9500u);
#endif
    }

    static const FourTaps& HorizontalBlur() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return horizontalBlur_;
#else
        return *reinterpret_cast<const FourTaps*>(0x008f9530u);
#endif
    }

    static const FourTaps& HalfPixelGrid() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return halfPixelGrid_;
#else
        return *reinterpret_cast<const FourTaps*>(0x008f9560u);
#endif
    }

    static const FullscreenTap& QuarterWeight() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return quarterWeight_;
#else
        return *reinterpret_cast<const FullscreenTap*>(0x008f9590u);
#endif
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static const FullscreenTap copy_;
    static const FourTaps verticalBlur_;
    static const FourTaps horizontalBlur_;
    static const FourTaps halfPixelGrid_;
    static const FullscreenTap quarterWeight_;
#endif
};

}  // namespace nfs::render
