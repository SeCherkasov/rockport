#include "game/car/effects/tire_state_effect.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emittersystem.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/math/scalar/interval.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include <bit>

namespace nfs::attrib {
struct Lookup_744890;
template<class ClassLookup>
CollectionHandle* NFS_THISCALL HandleBindByKey(CollectionHandle*, unsigned, unsigned, void*);
}
namespace nfs::math { void CopyMatrix4x4_444fe0(void*, const void*); }

namespace nfs::car {
namespace {
using AliasWord = unsigned __attribute__((may_alias));
const unsigned positiveZero = 0;

// Preserve the returned wide ST0 for the first test while publishing its F32
// copy first. A float parameter/result transport would add a rounding boundary.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned SampleIntensity(unsigned speed, unsigned low, unsigned high, unsigned* rounded) {
    unsigned status;
    asm volatile(
        "pushl %[high]\n\tpushl %[low]\n\tpushl %[speed]\n\t"
        "call %P[ramp]\n\tmovl %[rounded],%%edx\n\tfsts (%%edx)\n\t"
        "fcomps %[zero]\n\taddl $12,%%esp\n\tfnstsw %%ax\n\t"
        : "=&a"(status)
        : [speed] "m"(speed), [low] "m"(low), [high] "m"(high),
          [rounded] "m"(rounded), [zero] "m"(positiveZero),
          [ramp] "i"(&math::InverseLerp_401ae0)
        : "ecx", "edx", "st", "cc", "memory");
    return status & 0x4100u;
}
__attribute__((noipa)) bool PositiveIntensity(unsigned bits) {
    unsigned status;
    asm volatile("flds %[value]\n\tfcomps %[zero]\n\tfnstsw %%ax"
                 : "=a"(status) : [value] "m"(bits), [zero] "m"(positiveZero)
                 : "st", "cc");
    return (status & 0x4100u) == 0;
}
__attribute__((noipa)) void UpdateIncoming(TireStateEffect* owner,
                                          volatile TireEffectInput* incoming) {
    owner->UpdateIncoming(*incoming);
}
void StoreWord(void* target, unsigned offset, unsigned bits) {
    *reinterpret_cast<volatile AliasWord*>(static_cast<unsigned char*>(target) + offset) = bits;
}
}  // namespace

struct TireStateEffect::Creation {
    TireStateEffect* owner;
    unsigned key;
    attrib::CollectionHandle handle;
    volatile bool handleOwned = false;
};

TireStateEffect* TireStateEffect::Initialize() {
    dirty = 0;
    key = 0;
    emitter = nullptr;
    lowerSpeedBits = 0;
    upperSpeedBits = 0;
    idleUpdates = 0;
    return this;
}
void TireStateEffect::Reset() {
    emitter = nullptr;
    key = 0;
    lowerSpeedBits = 0;
    upperSpeedBits = 0;
    idleUpdates = 0;
    dirty = 1;
}
void TireStateEffect::Unsubscribe(render::EmitterGroup* held) {
    StoreWord(held, 0x18, *reinterpret_cast<volatile AliasWord*>(
        reinterpret_cast<unsigned char*>(held) + 0x18) | 0x80000u);
    // Native reloads the slot after marking the held group.
    emitter->ClearCompletionCallback();
}
void TireStateEffect::ReleaseEmitter() {
    auto* owner = this;
    asm volatile("" : "+r"(owner) : : "memory");
    auto* const held = owner->emitter;
    if (held) owner->Unsubscribe(held);
    owner->dirty = 1;
    owner->emitter = nullptr;
    owner->idleUpdates = 0;
}
void TireStateEffect::Adopt(const TireStateEffect& source) {
    const unsigned heldKey = source.key;
    lowerSpeedBits = source.lowerSpeedBits;
    upperSpeedBits = source.upperSpeedBits;
    if (key != heldKey) {
        key = heldKey;
        dirty = 1;
        idleUpdates = 0;
    }
}
void TireStateEffect::CreateEmitter(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    auto* owner = creation.owner;
    asm volatile("" : "+r"(owner) : : "memory");
    attrib::HandleBindByKey<attrib::Lookup_744890>(&creation.handle, creation.key, 0, nullptr);
    creation.handleOwned = true;
    auto* const collection = creation.handle.collection;
    if (!collection) return;
    auto* const made = render::EmitterSystem::Current().CreateGroup(collection, 0x40000000u);
    owner->emitter = made;
    if (made) {
        made->EnableEmission();
        render::EmitterGroup::SetCompletionCallback(
            owner->emitter, owner, reinterpret_cast<unsigned>(&TireEffectEmitterDeleted));
    }
    owner->dirty = 0;
    owner->idleUpdates = 0;
}
void TireStateEffect::ReleaseCreation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    if (!creation.handleOwned) return;
    // Native changes credit 0 to -1 before the normal handle release. The
    // runtime boundary also calls this cleanup on successful completion.
    creation.handleOwned = false;
    creation.handle.Release();
}
void TireStateEffect::EnsureEmitter() {
    auto* owner = this;
    asm volatile("" : "+r"(owner) : : "memory");
    auto* const held = owner->emitter;
    if (held) owner->Unsubscribe(held);
    const unsigned heldKey = owner->key;
    owner->emitter = nullptr;
    if (!heldKey || heldKey == 0xeec2271au) return;
    Creation creation;
    creation.owner = owner;
    creation.key = heldKey;
    platform::RunWithRuntimeCleanup(CreateEmitter, ReleaseCreation, &creation);
}
void TireStateEffect::RetireEmitter(render::EmitterGroup* held) {
    auto* owner = this;
    asm volatile("" : "+r"(owner) : : "memory");
    owner->Unsubscribe(held);
    owner->emitter = nullptr;
    owner->dirty = 1;
    owner->idleUpdates = 0;
}
void TireStateEffect::PlaceAndAdvance(volatile TireEffectInput& incoming, unsigned intensityBits) {
    auto* owner = this;
    asm volatile("" : "+r"(owner) : : "memory");
    alignas(16) unsigned frame[16];
    math::CopyMatrix4x4_444fe0(frame, incoming.matrix);
    const auto* const position = reinterpret_cast<const volatile AliasWord*>(incoming.position);
    const unsigned x = position[0];
    const unsigned y = position[1];
    frame[12] = x;
    const unsigned z = position[2];
    frame[13] = y;
    frame[14] = z;
    frame[15] = 0x3f800000u;
    owner->emitter->SetTransform(frame);
    const float* const velocity = incoming.velocity;
    owner->emitter->SetInheritedVelocity(velocity);
    auto* const intensityTarget = owner->emitter;
    const unsigned step = incoming.stepBits;
    StoreWord(intensityTarget, 0x68, intensityBits);
    owner->emitter->Update(step);
    if (!owner->emitter->ParticleCount()) owner->idleUpdates = owner->idleUpdates + 1u;
    if (std::bit_cast<int>(static_cast<unsigned>(owner->idleUpdates)) > 10)
        owner->RetireEmitter(owner->emitter);
}
void TireStateEffect::UpdateIncoming(volatile TireEffectInput& incoming) {
    auto* owner = this;
    asm volatile("" : "+r"(owner) : : "memory");
    const unsigned speed = incoming.speedBits;
    const unsigned high = owner->upperSpeedBits;
    const unsigned low = owner->lowerSpeedBits;
    unsigned intensity;
    const unsigned comparison = SampleIntensity(speed, low, high, &intensity);
    // Native JP after TEST AH,41 accepts either positive or unordered here.
    if (comparison == 0 || comparison == 0x4100u) {
        if (owner->dirty) owner->EnsureEmitter();
        if (!owner->emitter || !PositiveIntensity(intensity)) return;
        owner->PlaceAndAdvance(incoming, intensity);
    } else {
        auto* const held = owner->emitter;
        if (held) owner->RetireEmitter(held);
    }
}

TireStateEffect* NFS_THISCALL InitializeTireEffect(TireStateEffect* owner) { return owner->Initialize(); }
void NFS_THISCALL ResetTireEffect(TireStateEffect* owner) { owner->Reset(); }
void* TireEffectEmitterDeleted(void* owner) { static_cast<TireStateEffect*>(owner)->Reset(); return owner; }
void NFS_THISCALL ReleaseTireEmitter(TireStateEffect* owner) { owner->ReleaseEmitter(); }
void NFS_THISCALL AdoptTireEffect(TireStateEffect* owner, const TireStateEffect* source) { owner->Adopt(*source); }
void NFS_THISCALL EnsureTireEmitter(TireStateEffect* owner) { owner->EnsureEmitter(); }
__attribute__((naked, noipa)) void NFS_THISCALL UpdateTireEffect(
    TireStateEffect*, unsigned, const float*, const void*, unsigned, const float*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[update]\n\taddl $8,%%esp\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $20\n\t"
        : : [update] "i"(&UpdateIncoming) : "eax", "ecx", "edx", "cc", "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00738c10, nfs::car::InitializeTireEffect);
NFS_DIAGNOSTIC_CODE(0x00738c10, nfs::car::InitializeTireEffect);
NFS_BIND_CODE(0x00738c40, nfs::car::ResetTireEffect);
NFS_DIAGNOSTIC_CODE(0x00738c40, nfs::car::ResetTireEffect);
NFS_BIND_CODE(0x00738c60, nfs::car::TireEffectEmitterDeleted);
NFS_DIAGNOSTIC_CODE(0x00738c60, nfs::car::TireEffectEmitterDeleted);
NFS_BIND_CODE(0x00738c80, nfs::car::ReleaseTireEmitter);
NFS_DIAGNOSTIC_CODE(0x00738c80, nfs::car::ReleaseTireEmitter);
NFS_BIND_CODE(0x00738cb0, nfs::car::AdoptTireEffect);
NFS_DIAGNOSTIC_CODE(0x00738cb0, nfs::car::AdoptTireEffect);
NFS_BIND_CODE(0x007451d0, nfs::car::EnsureTireEmitter);
NFS_DIAGNOSTIC_CODE(0x007451d0, nfs::car::EnsureTireEmitter);
NFS_BIND_CODE(0x00745290, nfs::car::UpdateTireEffect);
NFS_DIAGNOSTIC_CODE(0x00745290, nfs::car::UpdateTireEffect);
