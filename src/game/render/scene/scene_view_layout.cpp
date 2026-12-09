#include "game/runtime/flow/manager.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/render/scene/scene_view.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
int RingHasNodes_738840();
}
namespace nfs::frontend {
unsigned char SingleRaceHudWanted_595d40(int slot);
}

namespace nfs::render {
namespace {

template <class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

template <class T>
volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(base) + offset);
}

// Only the prefix used by layout selection is described here.
struct __attribute__((may_alias)) ViewportPrefix {
    unsigned char unknown00[0x10];
    int volatile enabled;
    int volatile width;
    int volatile height;
};
static_assert(offsetof(ViewportPrefix, enabled) == 0x10);
static_assert(offsetof(ViewportPrefix, width) == 0x14);
static_assert(offsetof(ViewportPrefix, height) == 0x18);
static_assert(sizeof(ViewportPrefix) == 0x1c);

SceneView& PrimaryView() {
    return *::nfs::OpaqueAt<SceneView>(NFS_AT(bss_00919650));
}

SceneView& SecondaryView() {
    return *::nfs::OpaqueAt<SceneView>(NFS_AT(bss_00919730));
}

SceneView& RearView() {
    return *::nfs::OpaqueAt<SceneView>(NFS_AT(bss_009197A0));
}

unsigned RegistryHead(SceneView& view) {
    return reinterpret_cast<unsigned>(&view.firstCameraMover);
}

bool HasOwner(unsigned node, unsigned head) {
    return node != head && node != 0 && node - 4u != 0;
}

void* RegistryOwner(unsigned node, unsigned head) {
    return node == head || node == 0 ? nullptr
                                   : reinterpret_cast<void*>(node - 4u);
}

bool AskViewer(void* owner) {
    using Query = unsigned char NFS_THISCALL(void* self);
    void** const table = At<void**>(owner, 0);
    return reinterpret_cast<Query*>(table[0x24 / 4])(owner) != 0;
}

void SetRearViewVisible(unsigned char visible) {
    Global<unsigned char>(NFS_AT(bss_00919968)) = visible;
}

}  // namespace

unsigned SceneViewLayout::RequestedCameraMode() {
    return RequestedCameraModeSlot();
}

void SceneViewLayout::SelectLayout() {
    const int overrideMode = Global<int>(NFS_AT(bss_00982B44));
    const int standing = static_cast<int>(RequestedCameraMode());
    const int active = overrideMode != 0 ? overrideMode : standing;
    if (Global<int>(NFS_AT(bss_00982B40)) != active) {
        Global<int>(NFS_AT(bss_00982B40)) = active;
    }

    // Publish this frame's choice before updating the standing choice.
    if (standing == 1) {
        SceneView& primary = PrimaryView();
        const unsigned first = reinterpret_cast<unsigned>(primary.firstCameraMover);
        void* const owner = RegistryOwner(first, RegistryHead(primary));
        Global<void*>(NFS_AT(bss_0093DA4C)) = owner;
        if (HasOwner(first, RegistryHead(primary))) {
            SceneView& secondary = SecondaryView();
            const unsigned second = reinterpret_cast<unsigned>(secondary.firstCameraMover);
            if (HasOwner(second, RegistryHead(secondary)) && !AskViewer(owner) &&
                ::nfs::frontend::SingleRaceHudWanted_595d40(1) != 0) {
                RequestedCameraModeSlot() = 2;
            }
        }
    } else if (standing == 2) {
        bool demote = true;
        SceneView& secondary = SecondaryView();
        const unsigned second = reinterpret_cast<unsigned>(secondary.firstCameraMover);
        if (HasOwner(second, RegistryHead(secondary))) {
            SceneView& primary = PrimaryView();
            const unsigned first = reinterpret_cast<unsigned>(primary.firstCameraMover);
            // Native 0x006CFBBE retains the null-owner boundary on this path.
            void* const owner = ::nfs::Opaque(RegistryOwner(first, RegistryHead(primary)));
            if (!AskViewer(owner) && ::nfs::frontend::SingleRaceHudWanted_595d40(1) != 0) {
                demote = false;
            }
        }
        if (demote) {
            RequestedCameraModeSlot() = 1;
        }
    }
}

void SceneViewLayout::ApplyViewports() {
    SceneView& primaryView = PrimaryView();
    SceneView& secondaryView = SecondaryView();
    SceneView& rearView = RearView();
    auto* const primary = static_cast<ViewportPrefix*>(primaryView.unknown60);
    auto* const secondary = static_cast<ViewportPrefix*>(secondaryView.unknown60);
    auto* const rear = static_cast<ViewportPrefix*>(rearView.unknown60);
    const int mode = Global<int>(NFS_AT(bss_00982B40));
    const int width = Global<int>(NFS_AT(bss_00982BE4));
    const int height = Global<int>(NFS_AT(bss_00982BE8));

    if (mode == 0) {
        primary->enabled = 0;
        At<unsigned char>(&primaryView, 8) = 0;
        secondary->enabled = 0;
        At<unsigned char>(&secondaryView, 8) = 0;
        rear->enabled = 0;
        At<unsigned char>(&rearView, 8) = 0;
        SetRearViewVisible(0);
    } else if (mode == 1 || mode == 2) {
        primary->width = width;
        primary->height = height;
        primary->enabled = 1;
        At<unsigned char>(&primaryView, 8) = 1;
        secondary->enabled = mode == 2;
        At<unsigned char>(&secondaryView, 8) = mode == 2;
        rear->width = 320;
        rear->height = 240;
        rear->enabled = 1;
        At<unsigned char>(&rearView, 8) = 1;
        SetRearViewVisible(1);
    }
}

void SceneViewLayout::UpdateRearView() {
    if (Global<int>(NFS_AT(publishedGameFlow,
            __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6 ||
        ::nfs::car::RingHasNodes_738840() == 0) {
        return;
    }
    auto* const head = ::nfs::OpaqueAt<unsigned char>(NFS_AT(frontendRenderingCarRing));
    auto* entry = Global<unsigned char*>(NFS_AT(frontendRenderingCarRing));
    while (entry != head) {
        if (At<int>(entry, 0x57c) == 0 && At<int>(entry, 0x31c) == 1) {
            // Every matching entry may overwrite the previous visibility.
            SetRearViewVisible(At<int>(entry, 0x318) != 0);
        }
        entry = At<unsigned char*>(entry, 0);
    }
}

void SceneViewLayout::Update() {
    SelectLayout();
    ApplyViewports();
    UpdateRearView();
}

// 0x006CFAD0: cdecl, no arguments, no consumed return value.
void SettleLayout_6cfad0() { SceneViewLayout::Update(); }

}  // namespace nfs::render

NFS_BIND_CODE(0x006cfad0, nfs::render::SettleLayout_6cfad0);
NFS_DIAGNOSTIC_CODE(0x006cfad0, nfs::render::SettleLayout_6cfad0);
