#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/render/scene/vehicle_effect_scale.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/world/scenery/screen_effect_views.h"
#include "game/render/scene/frame_counters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void UpdateLightFlareParameters();
}  // namespace nfs::attrib
namespace nfs::math {
void PlotAnchorMarks();
void SimpleModelAnim_Update();
}  // namespace nfs::math
namespace nfs::world {
void AddTunnelEffect_72aac0(void* view);
void TickSFX();
}  // namespace nfs::world



// PreDisplay, zEcstasy.obj.

// Per-frame work before the scene is drawn (zEcstasy.obj).

namespace nfs::render {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using Plain504c50Fn = void();
using View504c50Fn = void(void* view);

}  // namespace

// 0x00504C50, 175 bytes. Ticks the sound effects, the sun flare and the
// model animations, runs the tunnel bloom and the tinting over the two views
// 0x00919650 and 0x009196C0, updates the light flares, then moves the three
// counters 0x0091969C..A4 to 0x00915998, 0x00915110 and 0x00915F70 and
// clears them. The third, read unsigned (`fild` plus 0x00891214 when
// negative), scaled by 0x00895074 and taken from 0x0089096C, becomes the
// scale at 0x008F2260; below 0x008910F0 (the wide value, `test ah,0x5` +
// `jp` at 0x00504CEE) it is replaced by 0.25. cdecl, bare `ret`.
void PreDisplay_504c50() {
    ::nfs::Named<Plain504c50Fn>(&::nfs::world::TickSFX)();
    ::nfs::Named<Plain504c50Fn>(&::nfs::math::PlotAnchorMarks)();
    ::nfs::Named<Plain504c50Fn>(&::nfs::math::SimpleModelAnim_Update)();
    // ASI10039aeb..10039b08 jumps over retail00504c60..00504c88.
    if (xbox360_environment::ActiveGraphicsProfile() != GraphicsProfile::Xbox360) {
        ::nfs::Named<View504c50Fn>(&::nfs::world::AddTunnelEffect_72aac0)(
            reinterpret_cast<void*>(NFS_AT(bss_00919650)));
        ::nfs::Named<View504c50Fn>(&::nfs::world::AddTunnelEffect_72aac0)(
            reinterpret_cast<void*>(NFS_AT(bss_009196C0)));
        ::nfs::world::ScreenEffectViews::ApplyVehicleTint(
            reinterpret_cast<void*>(NFS_AT(bss_00919650)));
        ::nfs::world::ScreenEffectViews::ApplyVehicleTint(
            reinterpret_cast<void*>(NFS_AT(bss_009196C0)));
    }
    ::nfs::Named<Plain504c50Fn>(&::nfs::attrib::UpdateLightFlareParameters)();

    const unsigned first = NFS_OBJ(bss_00919650, .field_4C);
    const unsigned second = NFS_OBJ(bss_00919650, .field_50);
    NFS_OBJ(bss_00915998) = first;
    const unsigned third = NFS_OBJ(bss_00919650, .field_54);
    SecondDisplayCounterSnapshot() = second;
    NFS_OBJ(bss_00919650, .field_4C) = 0u;
    NFS_OBJ(bss_00919650, .field_50) = 0u;
    NFS_OBJ(bss_00919650, .field_54) = 0u;

    // 0x00504CB2..0x00504CCE: `fild` of the word, plus 2^32 when it reads
    // negative -- the exact unsigned value.
    long double count = static_cast<int>(third);
    if (static_cast<int>(third) < 0) {
        count += NFS_OBJ(sharedUnsigned32WrapFloat);
    }
    const long double scale =
        NFS_OBJ(sharedUnitAndBaseInterface, .unity) - count * NFS_OBJ(sharedFloat0p2);
    VehicleEffectScale() = scale;
    if (scale < NFS_OBJ(sharedFloatQuarter)) {
        VehicleEffectScale() = 0.25f;
    }
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00504c50, nfs::render::PreDisplay_504c50);
NFS_DIAGNOSTIC_CODE(0x00504c50, nfs::render::PreDisplay_504c50);
