#pragma once

#include <cstddef>
#include "game/render/particles/particlekind.h"

namespace nfs::attrib { struct Collection; }

namespace nfs::render {

struct EmitterCinematicState {
    unsigned char active;
    unsigned char unk_01[51];
};
static_assert(sizeof(EmitterCinematicState) == 0x34);
static_assert(offsetof(EmitterCinematicState, active) == 0);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern EmitterCinematicState emitterCinematicState __asm__("emitterCinematicState");
#endif

[[gnu::always_inline]] inline unsigned char& EmitterCinematicActive() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return emitterCinematicState.active;
#else
    return *reinterpret_cast<unsigned char*>(0x0091606cu);
#endif
}

struct Emitter;
struct EmitterGroup;
struct ParticlePrefix;

// Lookup headers at +0x360/+0x36c, initialized at 0x0050CAE0.
struct EmitterLookupTree {
    unsigned unk_00;
    void* head;
    unsigned size;
};
static_assert(sizeof(EmitterLookupTree) == 0x0c);
static_assert(offsetof(EmitterLookupTree, head) == 4);
static_assert(offsetof(EmitterLookupTree, size) == 8);

// Complete shared particle-system storage, including the trailing zero bytes.
// Fields at +0x0, +0x390, +0x394 are from the bodies at 0x00503C80,
// 0x00508B40, 0x00508C30, 0x005095A0 (their `this` traced to this class in
// the original: constructor, table slot or caller).
struct __attribute__((may_alias)) EmitterSystem {
    static EmitterSystem& Current();
    static int LoadWorldEffectsChunk(void* chunk);
    static int UnloadWorldEffectsChunk(void* chunk);
    void InitializeStorage();
    void ReleaseStorage();
    EmitterGroup* CreateGroupFromResource(const void* resource, unsigned flags);
    EmitterGroup* CreateGroupFromKey(const unsigned* key, unsigned flags);
    EmitterGroup* CreateGroup(::nfs::attrib::Collection* collection, unsigned flags);
    void* GetOrCreateEmitterData(unsigned collectionKey);
    void* GetOrCreateGroupData(unsigned collectionKey);
    void Update(unsigned timeStepBits);
    void UpdateParticles(float seconds);
    void AppendWorldTrigger(void* trigger);
    void RemoveWorldTrigger(void* trigger);
    static void UpdateWorldTriggerCooldowns();
    static int CollectWorldTriggers(const float* point, void** out);
    void ServiceWorldEffects();
    static void TriggerPlayerEffects();
    void UpdateInterestPoints();
    unsigned char IsWithinRange(const float* point, float reach,
                                unsigned mode, float fraction) const;
    static void BeginCinematic();
    static void EndCinematic();
    ParticlePrefix* AllocateParticle(Emitter& owner);
    void RemoveParticle(Emitter& source, ParticlePrefix& particle);
    void ClearParticles(Emitter& source);
    void RemoveEffects(unsigned flags);
    void RegisterGroup(EmitterGroup* group);
    void UnregisterGroup(EmitterGroup* group);
    void AttachLibrary(void* library);
    void DetachLibrary(void* library);
    void ClearTransientEffects();
    unsigned RefreshWorldEffects();

    int field_0;
    int field_4[kParticleKindCount];
    struct RingPrefix { void* next; void* previous; };
    RingPrefix field_10c[kParticleKindCount];
    unsigned char pad_31c[4];
    unsigned field_320;
    float field_324;
    float field_328;
    unsigned char pad_32c[0x4];
    unsigned field_330;
    float field_334;
    float field_338;
    unsigned char pad_33c[0x4];
    unsigned field_340;
    float field_344;
    float field_348;
    unsigned char pad_34c[0x4];
    unsigned field_350;
    float field_354;
    float field_358;
    unsigned char pad_35c[4];
    EmitterLookupTree emitterDataTree;
    EmitterLookupTree groupDataTree;
    void* field_378;
    void* field_37c;
    void* field_380;
    void* field_384;
    int field_388;
    void* field_38c;
    int field_390;
    int field_394;
    unsigned field_398;
    unsigned char* field_39c;
    unsigned char* field_3a0;
    unsigned char* field_3a4;
    unsigned char pad_3a8[8];

private:
    unsigned char* WorldEffectPairAt(unsigned index) const;
};

// Constructor 0x0050CAE0 supplies 66 rings of stride 8, then clears 66
// per-kind DWORDs. These declarations match existing static storage;
// indexed accesses are checked by ParticleKindCounter.
static_assert(sizeof(EmitterSystem::field_4) / sizeof(int) == kParticleKindCount);
static_assert(offsetof(EmitterSystem, field_4) == 4);
static_assert(offsetof(EmitterSystem, field_10c) == 0x10c);
static_assert(offsetof(EmitterSystem, field_38c) == 0x38c);
static_assert(offsetof(EmitterSystem, field_0) == 0x0);
static_assert(offsetof(EmitterSystem, field_320) == 0x320);
static_assert(offsetof(EmitterSystem, field_324) == 0x324);
static_assert(offsetof(EmitterSystem, field_328) == 0x328);
static_assert(offsetof(EmitterSystem, field_330) == 0x330);
static_assert(offsetof(EmitterSystem, field_334) == 0x334);
static_assert(offsetof(EmitterSystem, field_338) == 0x338);
static_assert(offsetof(EmitterSystem, field_340) == 0x340);
static_assert(offsetof(EmitterSystem, field_344) == 0x344);
static_assert(offsetof(EmitterSystem, field_348) == 0x348);
static_assert(offsetof(EmitterSystem, field_350) == 0x350);
static_assert(offsetof(EmitterSystem, field_354) == 0x354);
static_assert(offsetof(EmitterSystem, field_358) == 0x358);
static_assert(offsetof(EmitterSystem, emitterDataTree) == 0x360);
static_assert(offsetof(EmitterSystem, groupDataTree) == 0x36c);
static_assert(offsetof(EmitterSystem, field_378) == 0x378);
static_assert(offsetof(EmitterSystem, field_37c) == 0x37c);
static_assert(offsetof(EmitterSystem, field_380) == 0x380);
static_assert(offsetof(EmitterSystem, field_384) == 0x384);
static_assert(offsetof(EmitterSystem, field_388) == 0x388);
static_assert(offsetof(EmitterSystem, field_390) == 0x390);
static_assert(offsetof(EmitterSystem, field_394) == 0x394);
static_assert(offsetof(EmitterSystem, field_398) == 0x398);
static_assert(offsetof(EmitterSystem, field_39c) == 0x39c);
static_assert(offsetof(EmitterSystem, field_3a0) == 0x3a0);
static_assert(offsetof(EmitterSystem, field_3a4) == 0x3a4);

static_assert(offsetof(EmitterSystem, pad_3a8) == 0x3a8);
static_assert(sizeof(EmitterSystem::RingPrefix) == 8);
static_assert(sizeof(EmitterSystem) == 0x3b0);
static_assert(alignof(EmitterSystem) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern EmitterSystem g_emitterSystem;
#endif

inline EmitterSystem& EmitterSystem::Current() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return g_emitterSystem;
#else
    return *reinterpret_cast<EmitterSystem*>(0x009166c0u);
#endif
}

}  // namespace nfs::render
