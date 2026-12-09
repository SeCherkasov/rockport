#pragma once

#include "platform/render_gpu.h"

namespace nfs::platform::render {

// Features consumed by game quality policy, independent of a graphics SDK.
struct DeviceFeatures {
    unsigned maxAnisotropy = 1;
    unsigned textureUnits = 8;
    unsigned lightCount = 0;
    bool supportsBlendConstant = true;
    bool linearMipmaps = true;
    bool minAnisotropy = false;
    bool magAnisotropy = false;
    bool advancedMaterials = true;
    bool nonPowerOfTwoTextures = false;
    bool conditionalNonPowerOfTwoTextures = false;
    bool textureFeatures = true;
};
struct AdapterInfo {
    char description[128]{};
    unsigned vendorId = 0;
    unsigned deviceId = 0;
};
enum class MapAccess { Read, Write, ReadWrite };
struct ImageMapping { unsigned pitch; void* bits; };
struct ImageInfo {
    gpu::Extent size;
    gpu::Format format;
};
struct DisplayMode {
    unsigned width, height, refreshRate;
};
enum class SurfaceVertexLayout {
    PositionColourUv2, PositionNormalColourUv2, PositionColourUv3,
    PositionColourUv4, PositionColourFourUv2, ScreenColourUv2,
    PositionColourTwoUv2
};
struct VertexElement {
    gpu::VertexAttribute attribute;
    unsigned semantic = 0, semanticIndex = 0;
};
struct Presentation {
    unsigned width = 0, height = 0;
    gpu::Format colourFormat = gpu::Format::BGRA8;
    gpu::Format depthFormat = gpu::Format::Depth24Stencil8;
    unsigned samples = 1;
    bool opaqueAlpha = false;
    bool depthEnabled = true;
    bool vsync = true;
    void* window = nullptr;
};

}  // namespace nfs::platform::render
