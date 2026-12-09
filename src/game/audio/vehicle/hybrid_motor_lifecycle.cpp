#include "game/audio/vehicle/hybrid_motor_controller.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
using Construct4b4a20GraphFn = void NFS_THISCALL(void*, void*, int);
struct HybridLifetime {
    HybridMotorController* controller;
    volatile int stage;
};

void DestroyHybridBase(void* payload) {
    auto& lifetime = *static_cast<HybridLifetime*>(payload);
    lifetime.stage = -1;
    lifetime.controller->base.vtable = NFS_AT(rdata_00896AF0);
    lifetime.controller->base.Destroy();
}

void DestroyHybridSamples(void* payload) {
    auto& lifetime = *static_cast<HybridLifetime*>(payload);
    lifetime.stage = 0;
    lifetime.controller->samples.Destroy();
}

void UnwindHybrid(void* payload) {
    auto& lifetime = *static_cast<HybridLifetime*>(payload);
    if (lifetime.stage == 1) {
        // Native 0x86b568 releases the completed average before its base.
        platform::RunWithRuntimeCleanup(DestroyHybridSamples, UnwindHybrid, payload);
    } else if (lifetime.stage == 0) {
        DestroyHybridBase(payload);
    }
}

void ConstructHybrid(void* payload) {
    auto& lifetime = *static_cast<HybridLifetime*>(payload);
    HybridMotorController* const self = lifetime.controller;
    unsigned char* const at = reinterpret_cast<unsigned char*>(self);
    self->base.Initialize();
    lifetime.stage = 0;
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_00896CBC);
    ::nfs::CodeAt<Construct4b4a20GraphFn>(0x00653770u)(at + 0x44, at + 0x4c,
                                                      5);
    self->samples.Initialize(4);
    lifetime.stage = 1;
    At<unsigned>(self, 0xc0) = 0u;
    At<unsigned>(self, 0xc4) = 0u;
    At<unsigned>(self, 0xc8) = 0u;
    At<unsigned>(self, 0xcc) = 0u;
    self->samples.Flush(0);
    At<unsigned>(self, 0xb4) = 0u;
    At<unsigned>(self, 0xac) = 0u;
    At<unsigned>(self, 0xb0) = 0u;
    At<unsigned>(self, 0xd0) = 0u;
    At<unsigned>(self, 0x34) = 0u;
    At<unsigned>(self, 0x7c) = 0x46bb8000u;
    At<unsigned>(self, 0x4c) = 0u;
    At<unsigned>(self, 0x50) = 0u;
    At<unsigned>(self, 0x54) = 0u;
    At<unsigned>(self, 0x58) = 0u;
    At<unsigned>(self, 0x5c) = 0u;
    At<unsigned>(self, 0x60) = 0u;
    At<unsigned>(self, 0x64) = 0u;
    At<unsigned>(self, 0x68) = 0u;
    At<unsigned>(self, 0x6c) = 0u;
    At<unsigned>(self, 0x70) = 0u;
    At<unsigned>(self, 0x74) = 0u;
    At<unsigned>(self, 0x78) = 0u;
    At<unsigned short>(self, 0x82) = 0u;
    At<unsigned>(self, 0x78) = 0u;
    lifetime.stage = -1;
}
}  // namespace

// 0x004b4a20: only completed members participate in native unwind.
HybridMotorController* HybridMotorController::Construct() {
    HybridLifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup(ConstructHybrid, UnwindHybrid, &lifetime);
    return this;
}

// 0x004b4b00: the base is released even if the sample release unwinds.
void HybridMotorController::Destroy() {
    base.vtable = NFS_AT(rdata_00896CBC);
    HybridLifetime lifetime{this, 1};
    platform::RunWithRuntimeCleanup(DestroyHybridSamples, UnwindHybrid, &lifetime);
}
}  // namespace nfs::audio
