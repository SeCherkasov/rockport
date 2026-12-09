#pragma once

namespace nfs::render {

struct VisualTreatment;
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern VisualTreatment* visualTreatmentPublication __asm__("visualTreatmentPublication");
#endif

// Opaque visual treatment owned by the render singleton slot.
struct VisualTreatment {
    [[gnu::always_inline]] static inline VisualTreatment*& Publication() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return visualTreatmentPublication;
#else
        return *reinterpret_cast<VisualTreatment**>(0x00982af0u);
#endif
    }

    static VisualTreatment* Acquire();
};

}  // namespace nfs::render
