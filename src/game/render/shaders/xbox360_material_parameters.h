#pragma once

namespace nfs::render {
struct ShaderBase;

// Only the six dynamic environment views enter this phase; frontend cubes do not.
class ScopedXbox360DynamicEnvironment {
public:
    explicit ScopedXbox360DynamicEnvironment(void* device);
    ~ScopedXbox360DynamicEnvironment();
    ScopedXbox360DynamicEnvironment(const ScopedXbox360DynamicEnvironment&) = delete;
    ScopedXbox360DynamicEnvironment& operator=(const ScopedXbox360DynamicEnvironment&) = delete;
private:
    void* device_;
    bool previous_;
};
unsigned Xbox360EnvironmentColourMask(bool dynamicEnvironment, unsigned diffuseKey);
bool Xbox360DynamicEnvironmentActive();

enum Xbox360MaterialParameterIssue : unsigned {
    MissingMaterialLighting = 1u << 0,
    MissingMaterialSky = 1u << 1,
    MissingMaterialTexture = 1u << 2,
    MissingShadowMapProducer = 1u << 3,
    MissingParallaxProducer = 1u << 4,
    MissingSurfaceReflectionProducer = 1u << 5,
    MaterialParameterWriteFailed = 1u << 6,
    MissingMaterialResource = 1u << 7,
};

// These publish at the actual per-material/per-texture consumers. The caller
// keeps the PC path outside these functions and supplies the baseline record.
unsigned PublishXbox360LightMaterialParameters(ShaderBase&, const void* lighting);
unsigned PublishXbox360TextureMaterialParameters(ShaderBase&, const void* texture);
// The queued indexed consumer supplies its solid and original diffuse record.
unsigned PublishXbox360DrawAmbientParameters(ShaderBase&, const void* solid,
                                               const void* diffuse);

// Static unported contracts, separate from missing live inputs at draw time.
// No authored or runtime value is invented to clear these bits.
unsigned Xbox360MaterialParameterReadiness();
}  // namespace nfs::render
