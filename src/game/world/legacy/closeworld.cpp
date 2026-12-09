#include "game/world/effects/car_effect_resources.h"
#include "game/world/effects/skid_set.h"
#include "game/world/effects/skid_clan.h"
#include "game/world/scenery/visible_zone_marker.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void ResetWorldTime();
}  // namespace nfs::math
namespace nfs::memory {
void bVerifyPoolIntegrity(int pool_index);
}  // namespace nfs::memory



// CloseWorld, zWorld.obj.

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00733A90, 46 bytes. Closes the world: verifies pool 0
// (bVerifyPoolIntegrity 0x00465310), closes the visible zones (0x00728FE0),
// a pool (0x0072ED80), the region slots (0x00722310) and the car effects
// (0x00737980), resets the world time (0x00654030) -- all cdecl -- and
// stores 100000 at 0x008F8314. Cdecl, bare `ret`.
using CloseWorld733a90VerifyFn = void(int pool);
using CloseWorld733a90StepFn = void();

void CloseWorld_733a90() {
    // Preserve the original raw call frame, publication and physical replies.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "push 0x0\n\t"
        "call " NFS_ASM_CODE(4608784) "\n\t"
        "add esp,0x4\n\t"
        "call %P[closeMarker]\n\t"
        "call %P[shutdownClanPool]\n\t"
        "call %P[shutdownSkidResources]\n\t"
        "call %P[closeCarEffects]\n\t"
        "call " NFS_ASM_CODE(6635568) "\n\t"
        "mov DWORD PTR [" NFS_ASM_AT(data_008F8314, +0x0, 0x008f8314) "],0x186a0\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [closeMarker] "i"(&::nfs::world::VisibleZoneMarker::Shutdown),
          [closeCarEffects] "i"(&::nfs::world::CarEffectResources::Shutdown),
          [shutdownClanPool] "i"(&::nfs::world::SkidClan::ShutdownPool),
          [shutdownSkidResources] "i"(&::nfs::world::SkidSet::ShutdownResources)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00733a90, nfs::world::CloseWorld_733a90);
NFS_DIAGNOSTIC_CODE(0x00733a90, nfs::world::CloseWorld_733a90);
