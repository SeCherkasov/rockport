#include "game/sim/system.h"
#include "game/sim/system_publication.h"
#include "game/runtime/frame_deferral.h"

#if !defined(__x86_64__)
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"
#endif

namespace nfs::sim {
void SimSystem::UpdateCurrent() {
    // The deferred callback reloads the singleton at invocation time. Native
    // 6f6eb0 does not add a null check before entering the update operation.
    ReadPublishedSimSystem()->Update();
}

void SimSystem::DispatchFrame() {
    SimSystem* const system = ReadPublishedSimSystem();
    if (system == nullptr) return;
    const unsigned deferral =
#if defined(__x86_64__)
        simulationFrameState.deferral;
#else
        *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_00988DF4));
#endif
    if (deferral == 0u) {
        system->Update();
        return;
    }
    // Preserve callback identity and the provider's rejected-request policy.
    // It does not run this update synchronously when deferral is requested.
#if defined(__x86_64__)
    system->services->deferFrame(&SimSystem::UpdateCurrent, deferral, 0u, 0u);
#else
    game::FrameDeferral::Submit(CodeAddress(0x006f6eb0u), deferral, 0u, 0u);
#endif
}
}
