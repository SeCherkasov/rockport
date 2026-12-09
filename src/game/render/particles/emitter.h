#pragma once

#include <cstddef>

namespace nfs::render {

struct ParticlePrefix;

// Emitter, as its methods read it. Offsets are from the bodies at 0x004FE930,
// 0x004FEA70, 0x00509B30, 0x0050C160; the full size is not known.
struct Emitter {
    Emitter* Initialize(unsigned collectionKey, void* owner);
    void ReleaseResources();
    void MarkParticlesForRetirement();
    static void InitializeParticleAppearance(void* sizeCurve, void* colourCurve,
                                             ParticlePrefix* particle);
    void SpawnParticles(float seconds, float intensity);
    int AdvanceEmission(unsigned elapsedBits, float* leftover);

    void* next;
    void* previous;
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    int field_14;
    unsigned field_18;
    unsigned short field_1c;
    unsigned short field_1e;
    unsigned field_20[16];
    unsigned char pad_60[0x10];
    unsigned field_70;
    unsigned field_74;
    unsigned field_78;
    void* field_7c;
    void* field_80;
    void* field_84;
    void* field_88;
    void* field_8c;
};

// 50C3FB/50C3FE links the result of Construct50C160 into Group+8.
static_assert(offsetof(Emitter, next) == 0);
static_assert(offsetof(Emitter, previous) == 4);
static_assert(offsetof(Emitter, field_8) == 0x8);
static_assert(offsetof(Emitter, field_c) == 0xc);
// 50C1AC/50C1AF/50C201: DWORD initialization and signed _ftol result.
static_assert(offsetof(Emitter, field_10) == 0x10);
static_assert(offsetof(Emitter, field_14) == 0x14);
// 50C1C1..50C1EE writes exactly sixteen identity-matrix DWORDs.
static_assert(offsetof(Emitter, field_20) == 0x20);
static_assert(offsetof(Emitter, field_70) == 0x70);
static_assert(offsetof(Emitter, field_74) == 0x74);
// 50C220 initializes the pointer consumed/reloaded by 507EC3/507ED7.
static_assert(offsetof(Emitter, field_88) == 0x88);
// Original 0x0050C160 copies flags at +18 from the source record.
static_assert(offsetof(Emitter, field_18) == 0x18);
static_assert(offsetof(Emitter, field_1c) == 0x1c);
static_assert(offsetof(Emitter, field_1e) == 0x1e);
static_assert(offsetof(Emitter, field_78) == 0x78);
static_assert(offsetof(Emitter, field_7c) == 0x7c);
static_assert(offsetof(Emitter, field_80) == 0x80);
static_assert(offsetof(Emitter, field_84) == 0x84);
static_assert(offsetof(Emitter, field_8c) == 0x8c);

}  // namespace nfs::render
