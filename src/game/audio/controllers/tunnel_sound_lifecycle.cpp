#include "game/audio/controllers/tunnel_sound_detail.h"
#include "game/memory/allocation/heap.h"
#include "game/time/clock.h"
#include "platform/runtime_cleanup.h"
namespace nfs::math { long double RandomScaledFrom_45d9e0(float, unsigned*); }

namespace nfs::audio {
using namespace tunneldetail;
namespace {
struct TunnelLifetime {
    TunnelSoundController* controller;
    volatile bool baseReady;
};
void InitializeTunnel(void* payload) {
    auto& lifetime = *static_cast<TunnelLifetime*>(payload);
    auto& controller = *lifetime.controller;
    controller.base.Initialize();
    controller.InitializeFields();
    // Native 0x004b5562 grants base cleanup immediately before the first
    // external call. Successful construction discharges that credit.
    lifetime.baseReady = true;
    controller.occlusionTimer = static_cast<float>(
        ::nfs::math::RandomScaledFrom_45d9e0(
            1.0f, reinterpret_cast<unsigned*>(NFS_AT(bss_00911FE0))));
    Global<int>(NFS_AT(bss_00912128)) = static_cast<int>(::nfs::time::ReadTicker());
    NFS_OBJ(bss_0091212C) = 0;
    lifetime.baseReady = false;
}
void UnwindTunnelBase(void* payload) {
    auto& lifetime = *static_cast<TunnelLifetime*>(payload);
    if (lifetime.baseReady) {
        lifetime.baseReady = false;
        lifetime.controller->Destroy();
    }
}
}
// 0x004b5440/0x86b5e0: after base construction the native EH state owns
// exactly that base; callbacks from random/ticker retain its cleanup credit.
TunnelSoundController* TunnelSoundController::Construct() {
    TunnelLifetime lifetime{this, false};
    platform::RunWithRuntimeCleanup(InitializeTunnel, UnwindTunnelBase, &lifetime);
    return this;
}
// 0x004b55a0: the intermediate table is visible until base destruction starts.
void TunnelSoundController::Destroy() {
    base.vtable = NFS_AT(rdata_00896AF0);
    base.Destroy();
}
TunnelSoundController* TunnelSoundController::Delete(const volatile unsigned& flags) {
    Destroy();
    // 0x004be478 reads the physical incoming byte after the destructor.
    const auto& flagByte = reinterpret_cast<const volatile unsigned char&>(flags);
    if ((flagByte & 1) != 0 && this != nullptr) memory::HeapFree(this);
    return this;
}
void TunnelSoundController::InitializeFields() {

    unk_24 = 0;
    base.vtable = NFS_AT(rdata_00896D74);

    transition.value = 0;
    transition.elapsed = 0;
    transition.from = 0;
    transition.to = 0;
    StoreBits(transition.duration, 0.0f);
    transition.shape = 0;
    transition.complete = 1;

    scaledLevels[0] = 0;
    scaledLevels[1] = 0x7f;
    scaledLevels[2] = 0;
    scaledLevels[3] = 0;

    currentLevels[0] = 0;
    currentLevels[2] = 0;
    targetLevels[0] = 0;
    targetLevels[1] = 0;

    previousReverbIndex = 0;
    reverbIndex = -1;
    approachGain = 0;

    reverbType = 5;
    requestedReverbType = 5;

    StoreBits(currentLevels[1], 1.0f);
    StoreBits(currentLevels[3], 1.0f);
    StoreBits(targetLevels[2], 1.0f);
    StoreBits(targetLevels[3], 1.0f);

    eventPosition[0] = 0;
    eventPosition[1] = 0;
    eventPosition[2] = 0;
    approachEvent = 0;
    approachCooldown = 0;
    exitCooldown = 0;
    approachZone = 0;
    exitZone = 0;
    transitionRequested = 0;
    transitionPending = 0;
    transitionEvent = 0;

    // 0x004B5534. The second block over the same seven fields.
    StoreBits(transition.duration, 0.001f);  // 0x3A83126F
    transition.to = 0;
    transition.from = 0;
    transition.shape = 0;
    transition.complete = 0;
    transition.value = 0;
    transition.elapsed = 0;

    ditherPhase = 0;
    announceTransition = 0;

}

}  // namespace nfs::audio
