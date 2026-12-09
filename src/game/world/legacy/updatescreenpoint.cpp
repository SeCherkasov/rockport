#if defined(__x86_64__)
#include "game/world/render/screen_projection.h"
#include "game/math/precision_arithmetic.h"
namespace nfs::world {
void UpdateScreenPoint(ScreenPointState& self) {
    if (self.environment.flow != 6 || self.environment.enabled == 0)
        return;
    float screen[3];
    eViewPlatInterface_GetScreenPosition(&self.projection, screen, self.environment.point);
    math::WithPrecision([&]<class Real>() {
        using math::Calculation;
        auto round = [](Calculation v) { return math::RoundCalculation<Real>(v); };
        const int width = self.projection.width;
        // WidescreenFix computes its published Autosculpt width from the live
        // dimensions; zero dimensions retain its 640x480 fallback policy.
        const unsigned rawWidth = static_cast<unsigned>(self.projection.width);
        const unsigned rawHeight = static_cast<unsigned>(self.projection.height);
        const float aspect = math::StoreCalculation32(
            round(Calculation(rawWidth ? rawWidth : 640u) / Calculation(rawHeight ? rawHeight : 480u)));
        const float autosculpt = math::StoreCalculation32(round(Calculation(480) * aspect));
        const float x = math::StoreCalculation32(round(round(Calculation(autosculpt) / width) * screen[0]));
        const int height = self.projection.height;
        self.x = x;
        self.y = math::StoreCalculation32(round(round(Calculation(480) / height) * screen[1]));
    });
}
void UpdateScreenPoint_73d0c0(void* self) { UpdateScreenPoint(*static_cast<ScreenPointState*>(self)); }
} // namespace nfs::world
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/runtime/flow/manager.h"
#include "game/message/original_data/nis_pixelation_gate.h"
#include "game/render/device/resources.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/frontend/widescreen.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void NFS_THISCALL eViewPlatInterface_GetScreenPosition(void* self, void* result, const void* point);
}  // namespace nfs::world



// UpdateScreenPoint, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0073D0C0, 112 bytes. In state 6 (0x00925E90) with the byte 0x009B0A74
// set, projects the point 0x009B3540 through the view in the object's
// first word (0x006BE940, thiscall, out then point, writes three floats)
// and keeps the screen x scaled by 0x008AE8F8 / width (0x006BCDA0) at +0x4
// and y scaled by 0x008AF2C0 / height (0x006BCDB0) at +0x8, both rounded
// to floats. Thiscall, bare `ret`.
using Screen73d0c0ProjectFn = void NFS_THISCALL(void* self, void* result,
                                                const void* point);
using Screen73d0c0SizeFn = int();

void NFS_THISCALL UpdateScreenPoint_73d0c0(void* self) {
    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 6 ||
        Global<unsigned char>(NFS_AT(nisPixelationEnableStorage)) == 0) {
        return;
    }
    float screen[3];
    ::nfs::Named<Screen73d0c0ProjectFn>(&::nfs::world::eViewPlatInterface_GetScreenPosition)(
        At<void*>(self, 0x0), screen,
        reinterpret_cast<const void*>(NFS_AT(bss_009B3540)));
    const int width = ::nfs::render::DeviceResources::BackbufferWidth();
    // WidescreenFix 0x006C9C45 updates the shared float at 0x008AE8F8.
    const float x = static_cast<float>(
        ::nfs::frontend::widescreen::AutosculptWidth() / static_cast<long double>(width) *
        screen[0]);
    const int height = ::nfs::render::DeviceResources::BackbufferHeight();
    At<float>(self, 0x4) = x;
    At<float>(self, 0x8) = static_cast<float>(
        NFS_OBJ(sharedFloat480) / static_cast<long double>(height) *
        screen[1]);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0073d0c0, nfs::world::UpdateScreenPoint_73d0c0);
NFS_DIAGNOSTIC_CODE(0x0073d0c0, nfs::world::UpdateScreenPoint_73d0c0);

#endif
