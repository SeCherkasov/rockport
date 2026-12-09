#include "game/attrib/collections/collection_handle.h"
#include "game/car/effects/effects.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/render/effectlookup.h"
#include "game/math/legacy/rawmath.h"
#include "game/sim/effect.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::math {
float Clamp_401d70(float, float, float);
float InverseLerp_401ae0(float, float, float);
}
namespace nfs::car {
namespace {
template<class T>
T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using Word = unsigned __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
using HandleEntry = attrib::CollectionHandle* NFS_THISCALL(void*);
using OwnerEntry = void* NFS_THISCALL(void*);
using LookupEntry = void*(void*);

// Incoming words are borrowed, never copied into an argument packet. A cached
// reference callback can observe or alter the physical homes written below.
struct Incoming {
    volatile Word* words;
    Word Read(unsigned index) const { return words[index]; }
    template<class T = void> T* PointerAt(unsigned index) const {
        return reinterpret_cast<T*>(Read(index));
    }
    float FloatAt(unsigned index) const { return std::bit_cast<float>(Read(index)); }
    void Store(unsigned index, Word value) { words[index] = value; }
    void StoreFloat(unsigned index, long double value) {
        volatile float rounded = static_cast<float>(value);
        Store(index, std::bit_cast<unsigned>(static_cast<float>(rounded)));
    }
};
void** Table(void* object) { return *static_cast<void***>(object); }
void* Owner(Effects* effects) {
    return *reinterpret_cast<Pointer volatile*>(&effects->field_34);
}
unsigned Raw(const unsigned& value) {
    return *reinterpret_cast<const volatile Word*>(&value);
}
float Scalar(const float& value) {
    return *reinterpret_cast<const volatile float*>(&value);
}
attrib::CollectionHandle* Subject(void* owner) {
    return reinterpret_cast<HandleEntry*>(Table(owner)[0x44 / 4])(owner);
}
void* HolderOwner(void* owner) {
    return reinterpret_cast<OwnerEntry*>(Table(owner)[0x70 / 4])(owner);
}
void* FindOwner(void* key) {
    if (key == nullptr) return nullptr;
    void* pair = CodeAt<LookupEntry>(0x0041ad40u)(key);
    return pair == nullptr ? nullptr : HolderOwner(pair);
}
void Rebind(void* reference, void* context, void* subject, unsigned key) {
    attrib::EffectLookup::Resolve(reinterpret_cast<attrib::EffectLookup*>(reference),
        static_cast<attrib::CollectionHandle*>(context),
        static_cast<attrib::CollectionHandle*>(subject), key);
}
void* Collection(void* context) {
    return *reinterpret_cast<Pointer volatile*>(static_cast<unsigned char*>(context) + 4);
}
float F32(Word bits) { return std::bit_cast<float>(bits); }
void Fence() { asm volatile("" ::: "memory"); }
}

// 6A7A20: persistent request. The first root is compared at x87 width;
// the second root is rounded for thresholds. Each square occupies actual S+C.
struct Effects::ContinuousEmission {
    Effects& effects;
    Incoming incoming;
    void* context = nullptr;
    void* resolved = nullptr;
    float length = 0;

    bool Resolve() {
        const float* velocity = incoming.PointerAt<float>(2);
        const long double x = velocity[0], y = velocity[1], z = velocity[2];
        incoming.StoreFloat(2, (x * x + y * y) + z * z);
        const long double reach = math::SquareRootRaw(incoming.FloatAt(2));
        if (!(reach > NFS_OBJ(sharedUnitAndBaseInterface, .unity))) return false;
        const long double nextX = velocity[0], nextY = velocity[1], nextZ = velocity[2];
        incoming.StoreFloat(2, (nextY * nextY + nextZ * nextZ) + nextX * nextX);
        long double root = math::SquareRootRaw(incoming.FloatAt(2));
        asm volatile("" : "+t"(root) :: "memory");
        void* owner = Owner(&effects);
        asm volatile("" : "+r"(owner), "+t"(root) :: "memory");
        length = static_cast<float>(root);
        asm volatile("" : "+m"(length) :: "memory");
        unsigned key = incoming.Read(4);
        asm volatile("" : "+r"(key) :: "memory");
        void* subject = Subject(owner);
        context = incoming.PointerAt(0);
        Rebind(&effects.field_70, context, subject, key);
        unsigned low = Raw(effects.field_88), high = Raw(effects.field_8c);
        incoming.Store(2, low);
        incoming.Store(4, high);
        Fence();
        resolved = reinterpret_cast<attrib::CollectionRef*>(&effects.field_70)->Resolve();
        if (resolved == nullptr || length < incoming.FloatAt(2) ||
            incoming.FloatAt(4) <= incoming.FloatAt(2)) {
            *reinterpret_cast<volatile unsigned char*>(&effects.field_dc) = 1;
            return false;
        }
        return true;
    }
    unsigned char Publish() {
        // Threshold homes are read again after Resolve, as in the native body.
        const long double numerator = static_cast<long double>(length) - incoming.FloatAt(2);
        const long double denominator = static_cast<long double>(incoming.FloatAt(4)) - incoming.FloatAt(2);
        const float share = math::Clamp_401d70(static_cast<float>(numerator / denominator),
                                             F32(0x3dcccccd), F32(0x3f800000));
        const float* heading = incoming.PointerAt<float>(3);
        volatile float scaled[3];
        scaled[0] = static_cast<float>(static_cast<long double>(share) * heading[0]);
        scaled[1] = static_cast<float>(static_cast<long double>(share) * heading[1]);
        scaled[2] = static_cast<float>(static_cast<long double>(share) * heading[2]);
        void* found = FindOwner(incoming.PointerAt(5));
        void* collection = Collection(context);
        asm volatile("" : "+r"(collection) :: "memory");
        void* origin = incoming.PointerAt(1);
        reinterpret_cast<sim::SimEffect*>(&effects.field_90)->Set(
            resolved, origin, const_cast<const float*>(scaled),
            reinterpret_cast<unsigned>(collection), found != nullptr, 0);
        *reinterpret_cast<volatile unsigned char*>(&effects.field_dc) = 0;
        Fence();
        *reinterpret_cast<volatile Word*>(&effects.field_e8) = 0x3e4ccccd;
        return 1;
    }
};

// 6A7BD0: one-shot request. The share is published to actual S+10 before
// the refusal comparison; only its rounded slot is used for vector scaling.
struct Effects::ImpactEmission {
    Effects& effects;
    Incoming incoming;
    void* resolved = nullptr;

    bool Resolve() {
        const float* velocity = incoming.PointerAt<float>(3);
        const long double x = velocity[0], y = velocity[1], z = velocity[2];
        if (!((x * x + y * y) + z * z > NFS_OBJ(sharedUnitAndBaseInterface, .unity))) return false;
        void* owner = Owner(&effects);
        asm volatile("" : "+r"(owner) :: "memory");
        unsigned key = incoming.Read(5);
        asm volatile("" : "+r"(key) :: "memory");
        void* subject = Subject(owner);
        void* context = incoming.PointerAt(0);
        Rebind(&effects.field_50, context, subject, key);
        resolved = reinterpret_cast<attrib::CollectionRef*>(&effects.field_50)->Resolve();
        if (resolved == nullptr) return false;
        float high = Scalar(effects.field_6c);
        asm volatile("" : "+m"(high) :: "memory");
        float low = Scalar(effects.field_68);
        const float amount = incoming.FloatAt(1);
        float share = math::InverseLerp_401ae0(amount, low, high);
        asm volatile("fsts %1" : "+t"(share), "=m"(incoming.words[3]) :: "memory");
        return !(share <= 0.0f);
    }
    unsigned char Publish() {
        void* found = FindOwner(incoming.PointerAt(6));
        const float* heading = incoming.PointerAt<float>(4);
        const float share = incoming.FloatAt(3);
        volatile float scaled[3];
        long double first = static_cast<long double>(share) * heading[0];
        asm volatile("" : "+t"(first) :: "memory");
        void* owner = Owner(&effects);
        asm volatile("" : "+r"(owner), "+t"(first) :: "memory");
        scaled[0] = static_cast<float>(first);
        scaled[1] = static_cast<float>(static_cast<long double>(share) * heading[1]);
        long double third = static_cast<long double>(share) * heading[2];
        asm volatile("" : "+t"(third) :: "memory");
        void* contextCollection = Collection(incoming.PointerAt(0));
        asm volatile("" : "+r"(contextCollection), "+t"(third) :: "memory");
        scaled[2] = static_cast<float>(third);
        asm volatile("" : "+r"(contextCollection) :: "memory");
        void* subjectCollection = Collection(Subject(owner));
        asm volatile("" : "+r"(subjectCollection) :: "memory");
        void* holderOwner = HolderOwner(owner);
        void* origin = incoming.PointerAt(2);
        sim::SimEffect::Fire(resolved, origin, const_cast<const float*>(scaled),
                             holderOwner, subjectCollection, contextCollection, found);
        return 1;
    }
};
unsigned char Effects::EmitContinuousIncoming(Effects* effects, volatile unsigned* words) {
    ContinuousEmission operation{*effects, Incoming{words}};
    return operation.Resolve() ? operation.Publish() : 0;
}
unsigned char Effects::EmitImpactIncoming(Effects* effects, volatile unsigned* words) {
    ImpactEmission operation{*effects, Incoming{words}};
    return operation.Resolve() ? operation.Publish() : 0;
}

__attribute__((naked, noipa)) unsigned char NFS_THISCALL Effects::EmitContinuous(
    void*, void*, void*, const float*, const float*, unsigned, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $24"
                 :: "i"(&Effects::EmitContinuousIncoming) : "memory");
}
__attribute__((naked, noipa)) unsigned char NFS_THISCALL Effects::EmitImpact(
    void*, void*, float, const void*, const float*, const float*, unsigned, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $28"
                 :: "i"(&Effects::EmitImpactIncoming) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006a7a20, nfs::car::Effects::EmitContinuous);
NFS_DIAGNOSTIC_CODE(0x006a7a20, nfs::car::Effects::EmitContinuous);
NFS_BIND_CODE(0x006a7bd0, nfs::car::Effects::EmitImpact);
NFS_DIAGNOSTIC_CODE(0x006a7bd0, nfs::car::Effects::EmitImpact);
