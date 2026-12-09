#pragma once

#include "core/config.h"
#include "game/render/scene/xbox360_geometry_overlay.h"
#include "game/render/shaders/shader_types.h"
#include <array>
#include <cstdint>

namespace nfs::render::xbox360 {

// A tag belongs to an immutable geometry bank, not a numeric shader slot. The
// existing PC geometry loader never supplies an Xbox tag implicitly.
struct GeometrySource {
    GraphicsProfile profile;
    std::uint64_t generation;
};
struct GeometryShaderBinding {
    ShaderBase* shader=nullptr;
    std::uint64_t sourceGeneration=0;
    std::uint64_t ownerGeneration=0;
};

// Materials and declarations are independent from PC's semantic depth owners.
// Reset invalidates every previously issued Xbox binding by generation.
class ExclusiveShaderBank {
public:
    ~ExclusiveShaderBank();
    bool Prepare(void* nativeDevice,platform::render::SharedMaterialParameters*);
    void Reset();
    bool Ready() const { return ready_; }
    bool PrepareGrassTextures(void* nativeDevice);
    bool PrepareWaterTextures();
    GeometryShaderBinding Resolve(const GeometrySource&,unsigned incomingType);
    bool IsCurrent(const GeometryShaderBinding&) const;
private:
    std::array<ShaderBase,5> shaders_{};
    std::array<std::array<ShaderParam,kShaderParamCount>,5> parameters_{};
    std::uint64_t generation_=1;
    bool ready_=false;
};

// These endpoints are for the next immutable geometry-bank loader. They do not
// rewrite existing element+34 pointers or reinterpret cached PC vertex bytes.
GeometryShaderBinding ResolveGeometryShader(void* nativeDevice,const GeometrySource&,unsigned incomingType);
bool IsGeometryShaderBindingCurrent(void* nativeDevice,const GeometryShaderBinding&);
unsigned ExclusiveGeometryReadiness();
} // namespace nfs::render::xbox360
