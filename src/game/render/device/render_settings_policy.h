#pragma once

#include <cstdint>

namespace nfs::frontend { struct DisplaySettings; }

namespace nfs::render {

// Applies device limits and quality defaults to the shared video settings.
class RenderSettingsPolicy final {
public:
    // Cdecl, no words; both established clients discard the physical tail reply.
    static void SettleAdapterQuality() __attribute__((noipa, force_align_arg_pointer));
    // The native score remains wide in ST0; quality consumes its ftol2 low DWORD.
    static long double AdapterLimit(const void* adapter)
        __attribute__((noipa, force_align_arg_pointer));
    static int AdapterQuality(const void* adapter)
        __attribute__((noipa, force_align_arg_pointer));
    static void DetectDeviceLimits();
    static void ResetTierDefaults();
    static void ClampToCapabilities();
    static void ApplyTierDefaults();
    // Changes only the supplied draft; retains its current resolution.
    static void ApplyTierDefaultsToDraft(frontend::DisplaySettings& settings, unsigned tier);
    static int IsLegacyWindows();
    static std::int32_t& CarEnvironmentMapLimit();

private:
    static unsigned ProbeProcessorTierAddress();
    static void MeasureAdapterQuality();
    static void ApplyAdapterQualityOverrides();
    static void ApplyPlatformQualityPolicy();
};

}  // namespace nfs::render
