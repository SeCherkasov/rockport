#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::render { struct EmitterGroup; }
namespace nfs::world {
struct __attribute__((may_alias)) VehicleEmitterInput {
    const float* matrix;
    unsigned key;
    unsigned stepBits;
    unsigned lifetimeBits;
    const float* velocity;
};
static_assert(sizeof(VehicleEmitterInput) == 20);

// A vehicle connection's pooled 0x60-byte effect record. The local transform
// is borrowed by Fire as well as by the persistent emitter update.
struct __attribute__((may_alias)) VehicleEmitterEffect {
    unsigned char unk_00[0x10];
    float localTransform[16];
    render::EmitterGroup* volatile emitter;
    unsigned volatile key;
    unsigned char unk_58[8];

    void Drop();
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    void UpdateIncoming(volatile VehicleEmitterInput& incoming);
private:
    struct Creation;
    static void CreateEmitter(void* payload);
    static void ReleaseCreation(void* payload);
    void PlaceAndAdvance(volatile VehicleEmitterInput& incoming);
};
static_assert(offsetof(VehicleEmitterEffect, localTransform) == 0x10);
static_assert(offsetof(VehicleEmitterEffect, emitter) == 0x50);
static_assert(offsetof(VehicleEmitterEffect, key) == 0x54);
static_assert(sizeof(VehicleEmitterEffect) == 0x60);

void NFS_THISCALL DropVehicleEmitter(void* effect);
void NFS_THISCALL UpdateVehicleEmitter(VehicleEmitterEffect* effect,
    const float* matrix, unsigned key, unsigned stepBits,
    unsigned lifetimeBits, const float* velocity);
}  // namespace nfs::world
