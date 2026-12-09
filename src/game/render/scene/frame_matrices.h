#pragma once

namespace nfs::render {

// The fallback world matrix has one shared address across rendering and geometry.
inline constexpr unsigned kDefaultWorldTransformElements = 16;
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
alignas(16) extern float defaultWorldTransform[kDefaultWorldTransformElements];
#endif

inline float* DefaultWorldTransform() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return defaultWorldTransform;
#else
    return reinterpret_cast<float*>(0x00987ab0u);
#endif
}

struct FrameMatricesArguments;
struct FrameMatricesEntries;

// Publishes the selected view and object transform to the current shader.
class FrameMatrices {
public:
    static void Invalidate();
    static void Publish(const void* transform, int viewIndex);

private:
    friend struct FrameMatricesEntries;
    static void PublishArguments(FrameMatricesArguments& arguments);
};

}  // namespace nfs::render
