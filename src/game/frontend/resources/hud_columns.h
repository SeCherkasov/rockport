#pragma once
#include <cstddef>

namespace nfs::frontend {
struct HudResourceManager;

// The five shared resource handles consumed by HUD column nodes.
struct HudColumnResources {
    static constexpr unsigned Count = 5;
    volatile unsigned handles[Count];

    static HudColumnResources& Shared();
    void PrepareHandles();
    void QueueLoad(HudResourceManager& owner);
    void ApplyToScreen();
    void ReleaseHandles();

private:
    static void PublishColour(unsigned nodeKey, int colourSlot);
    void BindHandle(unsigned column, unsigned nodeKey);
};
static_assert(offsetof(HudColumnResources, handles) == 0);
static_assert(sizeof(HudColumnResources) == 5 * sizeof(unsigned));
}
