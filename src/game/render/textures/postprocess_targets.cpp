#include "game/render/geometry/screen_grid_buffers.h"
#include "game/render/shaders/shader_texture_state.h"
#include "game/render/textures/postprocess_targets.h"
#include "platform/render.h"
#include "game/render/textures/target_formats.h"
#include "game/render/device/presentation_record.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

constinit PostprocessTargets::ReducedSlots PostprocessTargets::reducedTextures_{};
constinit PostprocessTargets::ReducedSlots PostprocessTargets::reducedSurfaces_{};
static_assert(sizeof(PostprocessTargets::ReducedSlots) == 0x10);

namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
using ReducedExtents = int[PostprocessTargets::ReducedCount];
static_assert(sizeof(ReducedExtents) == 0x10);

constinit ReducedExtents reducedWidths{};
constinit ReducedExtents reducedHeights{};

volatile ReducedExtents& ReducedWidths() {
    return reducedWidths;
}

volatile ReducedExtents& ReducedHeights() {
    return reducedHeights;
}

void* volatile& LiveSlot(void*& slot) { return slot; }
void** OutputSlot(unsigned address) { return reinterpret_cast<void**>(address); }
void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }
void ReleaseSlot(void* volatile& slot) {
    void* const object = slot;
    if (object != nullptr) {
        ::nfs::platform::render::ReleaseObject(object);
        slot = nullptr;
    }
}

void ReleaseSlot(unsigned address) { ReleaseSlot(Global<void*>(address)); }
}  // namespace

struct PostprocessTargets::Requests {
    bool fullSize;
    bool multisample;
};
struct PostprocessTargets::Group {
    void** textures;
    void** surfaces;
    unsigned count;
};

PostprocessTargets::Requests PostprocessTargets::CaptureRequests() {
    const unsigned width = Global<unsigned>(NFS_AT(bss_00982BE4));
    const unsigned height = Global<unsigned>(NFS_AT(bss_00982BE8));
    Global<unsigned>(NFS_AT(data_008F9ADC)) = width;
    const unsigned firstFullSizeFlag = Global<unsigned>(NFS_AT(data_009017DC));
    Global<unsigned>(NFS_AT(data_008F9AE0)) = height;
    const bool fullSize = firstFullSizeFlag != 0 ||
        Global<unsigned>(NFS_AT(data_00901800)) != 0 ||
        Global<unsigned>(NFS_AT(data_009017F0)) != 0 ||
        Global<unsigned>(NFS_AT(data_00901810)) != 0 ||
        Global<unsigned>(NFS_AT(data_00901828)) != 0 ||
        Global<unsigned>(NFS_AT(data_009017D0)) != 0;
    const bool multisample = Global<unsigned>(NFS_AT(data_009017E0)) != 0 ||
                             Global<unsigned>(NFS_AT(data_009017FC)) != 0;
    return {fullSize, multisample};
}

void PostprocessTargets::ResetGroup(const Group& group) {
    for (unsigned index = 0; index != group.count; ++index) {
        LiveSlot(group.surfaces[index]) = nullptr;
        LiveSlot(group.textures[index]) = nullptr;
    }
}

void PostprocessTargets::SelectAndClear(void* surface) {
    using namespace ::nfs::platform::render;
    SetRenderTarget(Device(), 0, surface);
    SetDepthSurface(Device(), nullptr);
    ClearWords(Device(), 0, nullptr, 1, 0, 0, 0);
}

bool PostprocessTargets::AllocateGroup(const Group& group, bool reduced) {
    using namespace ::nfs::platform::render;
    for (unsigned index = 0; index != group.count; ++index) {
        const auto format = TargetFormats().sceneFilter;
        void* const device = Device();
        const unsigned height = reduced ? static_cast<unsigned>(ReducedHeights()[index])
                                        : Global<unsigned>(NFS_AT(data_008F9AE0));
        const unsigned width = reduced ? static_cast<unsigned>(ReducedWidths()[index])
                                       : Global<unsigned>(NFS_AT(data_008F9ADC));
        void*& textureSlot = group.textures[index];
        if (CreateImage(device, {{static_cast<unsigned>(width), static_cast<unsigned>(height)}, format, static_cast<unsigned>(1), 1, 1, true}, &textureSlot) != 0)
            return false;
        void* const texture = LiveSlot(textureSlot);
        void*& surfaceSlot = group.surfaces[index];
        if (GetTextureSurface(texture, 0, &surfaceSlot) != 0)
            return false;
        SelectAndClear(LiveSlot(surfaceSlot));
    }
    return true;
}

void PostprocessTargets::ReleaseGroup(const Group& group) {
    for (unsigned index = 0; index != group.count; ++index) {
        ReleaseSlot(LiveSlot(group.surfaces[index]));
        ReleaseSlot(LiveSlot(group.textures[index]));
    }
}

void PostprocessTargets::RebuildFullSize(bool enabled) {
    const Group group{OutputSlot(shader_texture_state::TextureAddress()),
                      OutputSlot(shader_texture_state::SurfaceAddress()), 2};
    ResetGroup(group);
    if (!enabled || AllocateGroup(group, false)) return;
    ReleaseGroup(group);
    const unsigned flags[] = {NFS_AT(data_00901810), NFS_AT(data_009017F0),
        NFS_AT(data_00901800), NFS_AT(data_009017DC), NFS_AT(data_00901898),
        NFS_AT(data_00901878), NFS_AT(data_00901888), NFS_AT(data_00901864)};
    for (unsigned address : flags) Global<unsigned>(address) = 0;
}

void PostprocessTargets::RebuildMultisample(bool enabled) {
    using namespace ::nfs::platform::render;
    Global<void*>(NFS_AT(bss_0093E7BC)) = nullptr;
    Global<void*>(NFS_AT(bss_00982960)) = nullptr;
    Global<void*>(NFS_AT(bss_0093E7B8)) = nullptr;
    if (!enabled) return;
    const auto format = TargetFormats().postprocess;
    void* const device = Device();
    const unsigned height = Global<unsigned>(NFS_AT(bss_00982BE8));
    const unsigned width = Global<unsigned>(NFS_AT(bss_00982BE4));
    bool made = false;
    if (CreateImage(device, {{static_cast<unsigned>(width), static_cast<unsigned>(height)}, format, static_cast<unsigned>(1), 1, 1, true}, OutputSlot(NFS_AT(bss_0093E7BC))) == 0) {
        void* const texture = Global<void*>(NFS_AT(bss_0093E7BC));
        long result = GetTextureSurface(texture, 0, OutputSlot(NFS_AT(bss_00982960)));
        if (result == 0) SelectAndClear(Global<void*>(NFS_AT(bss_00982960)));
        const int quality = Global<int>(NFS_AT(data_00901808));
        // An enabled multisample allocation replaces even a failed surface
        // result. Keep this native decision instead of short-circuiting it.
        if (quality > 0) {
            void* const currentDevice = Device();
            const auto currentFormat = TargetFormats().postprocess;
            const unsigned currentHeight = Global<unsigned>(NFS_AT(bss_00982BE8));
            const unsigned currentWidth = Global<unsigned>(NFS_AT(bss_00982BE4));
            result = CreateSurface(currentDevice, {{currentWidth, currentHeight}, currentFormat, 1, 1, detail::Presentation().samples, true}, OutputSlot(NFS_AT(bss_0093E7B8)));
        } else {
            Global<void*>(NFS_AT(bss_0093E7B8)) = nullptr;
        }
        made = result == 0;
    }
    if (made) return;
    ReleaseSlot(NFS_AT(bss_00982960));
    ReleaseSlot(NFS_AT(bss_0093E7BC));
    ReleaseSlot(NFS_AT(bss_0093E7B8));
    const unsigned flags[] = {NFS_AT(data_009017FC), NFS_AT(data_009017E0),
                              NFS_AT(data_00901884), NFS_AT(data_00901868)};
    for (unsigned address : flags) Global<unsigned>(address) = 0;
}

void PostprocessTargets::UpdateReducedExtents() {
    const int width = Global<int>(NFS_AT(bss_00982BE4));
    const int height = Global<int>(NFS_AT(bss_00982BE8));
    // Signed integer division rounds toward zero, including negative inputs.
    constexpr unsigned smallest = ReducedCount - 1;
    for (unsigned index = 0; index != smallest; ++index)
        ReducedHeights()[index] = height / 4;
    ReducedWidths()[smallest] = width / 32;
    for (unsigned index = 0; index != smallest; ++index)
        ReducedWidths()[index] = width / 4;
    ReducedHeights()[smallest] = height / 32;
}

void PostprocessTargets::RebuildReduced() {
    UpdateReducedExtents();
    const Group group{ReducedTextures(), ReducedSurfaces(), ReducedCount};
    ResetGroup(group);
    if (AllocateGroup(group, true)) return;
    ReleaseGroup(group);
    const unsigned flags[] = {NFS_AT(data_009017F0), NFS_AT(data_009017FC),
                              NFS_AT(data_00901878), NFS_AT(data_00901884)};
    for (unsigned address : flags) Global<unsigned>(address) = 0;
}

void*& PostprocessTargets::ColourRampSlot() {
    static constinit void* colourRamp{};
    return colourRamp;
}

void* PostprocessTargets::ColourRamp() {
    void* volatile& slot = ColourRampSlot();
    return slot;
}

void PostprocessTargets::EnsureLookupTextures() {
    using namespace ::nfs::platform::render;
    if (Global<unsigned char>(NFS_AT(bss_00988540)) != 0) return;
    auto format = TargetFormats().colourRamp;
    void* device = Device();
    unsigned edge = Global<unsigned>(NFS_AT(data_008F9AF0));
    Global<unsigned char>(NFS_AT(bss_00988540)) = 1;
    CreateImage(device, {{static_cast<unsigned>(edge), static_cast<unsigned>(edge)}, format, static_cast<unsigned>(1), 1, 1, false}, OutputSlot(NFS_AT(bss_0098298C)));
    format = TargetFormats().colourRamp;
    device = Device();
    unsigned height = Global<unsigned>(NFS_AT(data_008F9AF8));
    CreateImage(device, {{static_cast<unsigned>(1), static_cast<unsigned>(height)}, format, static_cast<unsigned>(1), 1, 1, false}, &ColourRampSlot());
    format = TargetFormats().visualLookup;
    device = Device();
    edge = Global<unsigned>(NFS_AT(data_008F9B00));
    CreateImage(device, {{static_cast<unsigned>(edge), static_cast<unsigned>(2)}, format, static_cast<unsigned>(1), 1, 1, false}, OutputSlot(NFS_AT(bss_0093D068, 4)));
    format = TargetFormats().contrastLookup;
    device = Device();
    edge = Global<unsigned>(NFS_AT(data_008F9B08));
    CreateImage(device, {{static_cast<unsigned>(edge), static_cast<unsigned>(1)}, format, static_cast<unsigned>(1), 1, 1, false}, OutputSlot(NFS_AT(bss_00982900)));
}

void PostprocessTargets::Rebuild() {
    const Requests requests = CaptureRequests();
    RebuildFullSize(requests.fullSize);
    RebuildMultisample(requests.multisample);
    RebuildReduced();
    ScreenGridBuffers::Create();
    EnsureLookupTextures();
}

// Native returns the presence test in AL, with the pointer's high bytes in EAX.
unsigned QueryReducedTexture_6c2a80() {
    unsigned reply = reinterpret_cast<unsigned>(PostprocessTargets::ReducedTextures()[0]);
    return (reply & ~0xffu) | static_cast<unsigned>(reply != 0);
}

// Native cdecl0/C3; the sole setup caller discards the incidental EAX value.
void RebuildRenderSurfaces_6c2e60() { PostprocessTargets::Rebuild(); }
}  // namespace nfs::render

NFS_BIND_CODE(0x006c2a80, nfs::render::QueryReducedTexture_6c2a80);
NFS_DIAGNOSTIC_CODE(0x006c2a80, nfs::render::QueryReducedTexture_6c2a80);
NFS_BIND_CODE(0x006c2e60, nfs::render::RebuildRenderSurfaces_6c2e60);
NFS_DIAGNOSTIC_CODE(0x006c2e60, nfs::render::RebuildRenderSurfaces_6c2e60);
