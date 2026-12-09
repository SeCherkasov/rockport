#pragma once

#include "platform/render/resources.h"

namespace nfs::render {

// Renderer-owned device acquisition and interface slots shared by reset and shutdown.
// These operations borrow the existing storage and release its references only
// when explicitly requested; this service adds no automatic lifetime cleanup.
class DeviceResources {
public:
    // Cdecl, no arguments; preserves the full final 32-bit creation result.
    static long CreateDevice() __attribute__((noipa, force_align_arg_pointer));
    // Cdecl, no arguments; final reset HRESULT controls the rebuild and callers.
    static int ResetDevice() __attribute__((noipa, force_align_arg_pointer));
    // Cdecl, three words. The legacy refresh argument is not read by this policy.
    static void ConfigureDisplayMode(unsigned width, unsigned height, unsigned unusedRefresh)
        __attribute__((noipa, force_align_arg_pointer));
    // Refreshes compatibility on every call; device setup is completed once.
    static void InitializeOnce() __attribute__((noipa, force_align_arg_pointer));
    // Resolves and publishes the selected mode before reading its dimensions.
    static void ReadConfiguredDimensions(unsigned& width, unsigned& height);
    // Published size used by projection. A zero value is passed through.
    static int BackbufferWidth();
    static int BackbufferHeight();
    static void ReleaseRenderResources();
    static void ReleaseDeviceObjects();

    // Shared output packet for device and adapter capability queries.
    static platform::render::DeviceFeatures& Capabilities() {
        return capabilities_;
    }
    static const volatile platform::render::DeviceFeatures& VolatileCapabilities() {
        return Capabilities();
    }

    // Shared identifier output written by adapter probes and read by render policy.
    static platform::render::AdapterInfo& AdapterIdentity() {
        return adapterIdentity_;
    }
    static const volatile platform::render::AdapterInfo& VolatileAdapterIdentity() {
        return AdapterIdentity();
    }

private:
    static constinit platform::render::DeviceFeatures capabilities_;
    static constinit platform::render::AdapterInfo adapterIdentity_;
    static unsigned RefreshCompatibilityFlag();
    static void InitializeCapabilities();
    static void DisableInitialLights();
    static void ApplyConfiguredDisplayPolicy();
    static void BuildDisplayRecord(unsigned width, unsigned height);
    static void PrepareDeviceReset();
    static int ResetWithFallback();
    static void RebuildAfterDeviceReset();
    struct AdapterSelection { unsigned index; };
    static AdapterSelection SelectAdapter(void* initialApi, unsigned defaultIndex);
    static void ClearFirstFrame();
};

}  // namespace nfs::render
