#include "game/render/textures/scene_targets.h"
#include "platform/render.h"
#include "game/render/textures/target_formats.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
void** OutputSlot(unsigned address) { return reinterpret_cast<void**>(address); }
void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }
}  // namespace

void SceneTargets::CreateColour() {
    using namespace ::nfs::platform::render;
    const auto format = TargetFormats().scene;
    void* const device = Device();
    const unsigned height = Global<unsigned>(NFS_AT(data_008F900C));
    const unsigned width = Global<unsigned>(NFS_AT(data_008F9008));
    CreateImage(device, {{static_cast<unsigned>(width), static_cast<unsigned>(height)}, format, static_cast<unsigned>(1), 1, 1, true}, OutputSlot(NFS_AT(bss_00982A7C)));
    void* const texture = Global<void*>(NFS_AT(bss_00982A7C));
    GetTextureSurface(texture, 0, OutputSlot(NFS_AT(bss_00982A80)));
}

void SceneTargets::CreateDepth() {
    const auto format = TargetFormats().sceneDepth;
    void* const device = Device();
    // These dimensions are reloaded after the colour-surface callback.
    const unsigned height = Global<unsigned>(NFS_AT(data_008F900C));
    const unsigned width = Global<unsigned>(NFS_AT(data_008F9008));
    ::nfs::platform::render::CreateSurface(device, {{width, height}, format, 1, 1, 1, true}, OutputSlot(NFS_AT(bss_00982A84)));
}

unsigned SceneTargets::CreateAuxiliary() {
    using namespace ::nfs::platform::render;
    const auto format = TargetFormats().scene;
    void* const device = Device();
    CreateImage(device, {{static_cast<unsigned>(320), static_cast<unsigned>(200)}, format, static_cast<unsigned>(1), 1, 1, true}, OutputSlot(NFS_AT(bss_00982A14)));
    void* const texture = Global<void*>(NFS_AT(bss_00982A14));
    return static_cast<unsigned>(GetTextureSurface(texture, 0,
                                   OutputSlot(NFS_AT(bss_00982A18))));
}

unsigned SceneTargets::Create() {
    // The original setup continues after allocation errors without an early return.
    CreateColour();
    CreateDepth();
    const int auxiliaryCount = Global<int>(NFS_AT(bss_00982B18));
    if (auxiliaryCount <= 0) return static_cast<unsigned>(auxiliaryCount);
    return CreateAuxiliary();
}

// Native cdecl0: count on the disabled path, final surface HRESULT otherwise.
unsigned CreateTargets_6bcfa0() { return SceneTargets::Create(); }
}  // namespace nfs::render

NFS_BIND_CODE(0x006bcfa0, nfs::render::CreateTargets_6bcfa0);
NFS_DIAGNOSTIC_CODE(0x006bcfa0, nfs::render::CreateTargets_6bcfa0);
