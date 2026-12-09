#pragma once

namespace nfs::render {

// Rebuilds postprocessing surfaces after the display dimensions change.
class PostprocessTargets final {
public:
    static void Rebuild();
    static void* ColourRamp();

    static constexpr unsigned ReducedCount = 4;
    using ReducedSlots = void*[ReducedCount];
    static ReducedSlots& ReducedTextures() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return reducedTextures_;
#else
        return *reinterpret_cast<ReducedSlots*>(0x00982964u);
#endif
    }
    static ReducedSlots& ReducedSurfaces() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return reducedSurfaces_;
#else
        return *reinterpret_cast<ReducedSlots*>(0x00982990u);
#endif
    }
    static void* ReadReducedTexture(unsigned index) {
        return static_cast<void* volatile&>(ReducedTextures()[index]);
    }
    static void* ReadReducedSurface(unsigned index) {
        return static_cast<void* volatile&>(ReducedSurfaces()[index]);
    }

private:
    static ReducedSlots reducedTextures_;
    static ReducedSlots reducedSurfaces_;

    struct Requests;
    struct Group;
    static Requests CaptureRequests();
    static void ResetGroup(const Group&);
    static bool AllocateGroup(const Group&, bool reduced);
    static void ReleaseGroup(const Group&);
    static void SelectAndClear(void* surface);
    static void RebuildFullSize(bool enabled);
    static void RebuildMultisample(bool enabled);
    static void UpdateReducedExtents();
    static void RebuildReduced();
    static void EnsureLookupTextures();
    static void*& ColourRampSlot();
};

}  // namespace nfs::render
