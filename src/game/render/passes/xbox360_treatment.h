#pragma once

#include "platform/render_gpu.h"
#include <array>

namespace nfs::render::xbox360 {

struct alignas(16) Vector { float x, y, z, w; };
struct TreatmentParameters {
    std::array<Vector, 4> curveCoeffs;
    Vector visual;       // brightness, vignette, desaturation, combined brightness
    Vector hdr;          // vignette scale, adaptive luminance coefficient, bloom scale, branching
    Vector depthOfField; // focal distance, focal width, blur scale, enabled
    Vector blur;         // motion bias, radial strength, HDR enabled, unused
};
enum class HdrOperation : unsigned {
    Copy, AlphaTag, Downscale2, Downscale4, Downscale4Mrt,
    Gaussian13, Bloom16, BrightPass, SampleLuminance9, FinalHdr,
    Downscale4BilinearLuminance, Masked
};
struct HdrParameters {
    std::array<Vector, 16> sampleOffsets;
    std::array<Vector, 16> sampleWeights;
    Vector tone;    // middle gray, adapted luminance, bright threshold, bloom scale
    Vector control; // operation, reserved
};
static_assert(sizeof(TreatmentParameters) == 128);
static_assert(sizeof(HdrParameters) == 544);

// These targets are owned/resized by the profile renderer. The supplied ASI
// uses A8R8G8B8 UNORM, retaining alpha and saturation between treatment passes.
struct Targets {
    platform::render::gpu::Image* scene;
    platform::render::gpu::Image* depth;
    platform::render::gpu::Image* vignette;
    platform::render::gpu::Image* scaledColour;
    platform::render::gpu::Image* scaledHdr;
    platform::render::gpu::Image* defocus;
    platform::render::gpu::Image* bloomScratch[2];
    platform::render::gpu::Image* bloom;
    platform::render::gpu::Image* output;
    platform::render::gpu::Image* hdrPrefilter;
    platform::render::gpu::Image* hdrResize; // only above720 lines
};
struct Kernels {
    HdrParameters defocus;
    HdrParameters bloomHorizontal;
    HdrParameters bloomVertical;
};
// CPU producers recovered from X360Stuff.asi with its matching PDB (age16).
// Each input curve vector contains the four Bezier controls of one channel;
// channel0 produces curve.x, channels1..3 produce its RGB coefficients.
std::array<Vector,4> CalculateCurveCoeffs(const std::array<Vector,4>& channels);
struct AdaptationState { float luminance; bool firstFrame; };
void AdaptLuminance(AdaptationState&, float currentLuminance, float deltaSeconds,
                    float overrideLuminance);
float AdaptiveLuminanceCoefficient(float middleGray, float adaptedLuminance);
// Successful 64x64 readback, packed in the same byte order as the ASI surface.
// The shader writes equal RGB channels; its low byte is used by the CPU.
float CalculateLuminance(std::span<const std::uint32_t,4096> pixels, unsigned flowState);
void SetHdrParameters(TreatmentParameters&, HdrParameters&, float middleGray,
                      float adaptedLuminance, float brightThreshold, float bloomScale);
// The caller supplies the actual dimensions passed to the original producers.
HdrParameters Gaussian13Kernel(unsigned width, unsigned height);
platform::render::gpu::Extent HdrBaseExtent(platform::render::gpu::Extent);
void Bloom16Kernels(float renderWidth, HdrParameters& horizontal, HdrParameters& vertical);
struct VisualLookInputs {
    Vector monochromeCurve; // treatment fields14,24,34,44
    Vector colourCurve;     // treatment fields54,64,74,84
    Vector bloomCurve;      // treatment fieldsb4,c4,d4,e4
    Vector colourTint;      // treatment fieldsa0,a4,a8 (w unused)
    float monochromeAmount, colourAmount, desaturation; // fields90,94,98
    float brightnessPulse, vignettePulse; // fields174,17c
    float middleGray, adaptedLuminance;
    bool useColourBloomCurve, activeTreatment, updatePulseParameters;
};
void SetVisualLookParameters(TreatmentParameters&, const VisualLookInputs&);
// Camera fieldsb4/b8, reached through per-view slot40 and stride70.
void SetDepthOfFieldParameters(TreatmentParameters&, float cameraB4, float cameraB8);
// Technique selection uses unscaled b8/b4 from both player cameras.
bool UseBranchingTreatment(bool depthOfFieldEnabled, const std::array<float,4>& rawCameraFields);
struct Pass {
    bool treatment;
    platform::render::gpu::Image* target;
    std::array<platform::render::gpu::Image*, 6> textures; // GLSL bindings22..27
    HdrParameters hdr;
    TreatmentParameters visual;
    platform::render::gpu::Image* auxiliaryTarget = nullptr;
};
// Submission uploads the matching UBO at binding1, selects the corresponding
// Xbox shader pair, binds the output target, viewport and clamp/linear samplers, disables
// blending/depth, and draws a fullscreen rectangle. It must synchronously copy
// this descriptor before returning. Vignette sampler V wraps; other axes clamp.
using Submit = bool (*)(void* context, const Pass& pass);

// Performs the HDR/VT image chain using explicit scene/depth/alpha-tag inputs.
// Exposure and kernels are supplied by the treatment owner, never guessed from
// the PC spline LUT. Returns false before submission for missing/aliased targets.
bool Render(const Targets&, const TreatmentParameters&, const Kernels&,
            const Vector& tone, Submit, void* context);


struct ShaderCode {
    std::span<const std::uint32_t> hdrVertex, hdrFragment;
    std::span<const std::uint32_t> treatmentVertex, treatmentFragment;
};
struct FullscreenVertex {
    Vector position;
    std::array<Vector,8> coordinates;
};
struct FrameInputs {
    platform::render::gpu::Image* scene;
    platform::render::gpu::Image* depth;
    platform::render::gpu::Image* vignette;
    // Corners in triangle-strip order; all eight UVs come from the live game.
    std::array<FullscreenVertex,4> vertices;
};
struct DefocusPreparation {
    const FrameInputs& input;
    const TreatmentParameters& visual;
    const Kernels& kernels;
    // Optional same-frame depth resolve; source remains live through this call.
    platform::render::gpu::Surface depthSource{},depthDestination{};
    bool prepareDefocus=true;
};
struct GpuExposureInputs {
    AdaptationState previous;
    float delta, overrideLuminance, middleGray, visualMultiplier, inactiveVisual;
    bool activeTreatment;
};
class ProfileTreatment {
public:
    bool Prepare(platform::render::gpu::Device&, platform::render::gpu::Extent, const ShaderCode&);
    bool Render(const FrameInputs&, const TreatmentParameters&, const Kernels&, const Vector& tone);
    // Suppressed measurements still prepare the HDR sources for Render, leaving
    // pixels untouched when its consumer returns a flow-state constant.
    bool ReadLuminance(platform::render::gpu::Image& scene, std::span<std::uint32_t,4096> pixels,
                       bool measure = true, const DefocusPreparation* defocus = nullptr,
                       const GpuExposureInputs* exposure = nullptr);
    bool PrepareGpuExposure();
    bool SynchronizeExposure(AdaptationState&);
    void InvalidateGpuExposure() { exposureHistory_=false; exposureFrame_=false; }
    bool HasGpuExposureHistory() const { return exposureHistory_; }
    bool HasPendingExposure() const { return exposurePending_; }
    // Fullscreen format conversion also supports a multisampled display target.
    bool Present(platform::render::gpu::Image& scene, platform::render::gpu::Surface destination);
    platform::render::gpu::Image* Output() const { return images_[6].get(); }
    void Reset();
private:
    bool SubmitExposure(unsigned shader, platform::render::gpu::Image& target,
        platform::render::gpu::Image* input, platform::render::gpu::Image* previous,
        std::span<const std::byte> uniforms = {});
    bool AdvanceExposure(const GpuExposureInputs&, bool measure);
    bool exposureTried_=false, exposureHistory_=false, exposurePending_=false, exposureFrame_=false;
    unsigned exposureIndex_=0;
    std::array<std::unique_ptr<platform::render::gpu::Image>,4> exposureImages_;
    std::array<std::unique_ptr<platform::render::gpu::Shader>,6> exposureShaders_;
    static bool SubmitPass(void*, const Pass&);
    platform::render::gpu::Device* device_ = nullptr;
    platform::render::gpu::Extent size_{};
    platform::render::gpu::Image* preparedScene_ = nullptr;
    bool preparedDefocus_ = false;
    std::array<std::unique_ptr<platform::render::gpu::Image>,10> images_;
    std::array<std::unique_ptr<platform::render::gpu::Shader>,4> shaders_;
    std::array<std::unique_ptr<platform::render::gpu::Shader>,12> hdrOperations_;
    std::unique_ptr<platform::render::gpu::Shader> hdrPaired_;
    std::unique_ptr<platform::render::gpu::Buffer> vertices_;
};

} // namespace nfs::render::xbox360
