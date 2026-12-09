#pragma once

namespace nfs::platform::render { struct Material; }

namespace nfs::render {
struct ShaderBase;

enum Xbox360ParameterIssue : unsigned {
    MissingTreeMaterial = 1u << 0,
    MissingFogDistanceScale = 1u << 1,
    MissingSkyAlphaTag = 1u << 2,
    MissingVolumeTexture = 1u << 3,
    ParameterWriteFailed = 1u << 4,
    MissingCarTreatment = 1u << 5,
};

// Called after the shader's device hook and before BeginMaterial, only for the
// committed Xbox profile. Returns unresolved source contracts, never readiness
// inferred from a default-zero parameter. Does not change the 102-entry ABI.
unsigned PublishXbox360Parameters(ShaderBase&, void* nativeDevice);
// Covers inline game effect begins that do not enter ShaderExecution::Begin.
long BeginMaterialWithXbox360Parameters(platform::render::Material*, unsigned* passes, unsigned flags);
// Exact FE transform-phase setup for the authored fe/fe_mask/worldprelit owners.
unsigned PublishXbox360FrontendParameters(void* nativeDevice);
// Read-only aggregate for the profile transaction. Does not publish fallback
// values or allocate resources; any nonzero issue mask keeps readiness closed.
unsigned Xbox360ParameterReadiness(void* nativeDevice);
}  // namespace nfs::render
