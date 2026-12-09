#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/effects/car_effects.h"
#include "game/car/effects/car_collision_effects.h"
#include "game/math/legacy/rawmath.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/field.h"
#include "core/hook.h"
#include <bit>

namespace nfs::math { long double LengthOf_410180(const float*); }
namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Scalar = float __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
using Count = int NFS_THISCALL(void*);
using Object = void* NFS_THISCALL(void*);
using FillVector = void NFS_THISCALL(void*, float*);
using Position = const float* NFS_THISCALL(void*);

template<class Fn> Fn* Callback(void* object, unsigned slot) {
    auto* table = *reinterpret_cast<Pointer volatile*>(object);
    return reinterpret_cast<Fn*>(static_cast<void**>(table)[slot / 4]);
}
void* BodyOwner(CarEffects* owner) {
    return *reinterpret_cast<Pointer volatile*>(&owner->base.field_34);
}
float Value(const float& word) {
    return *reinterpret_cast<const volatile Scalar*>(&word);
}
void StoreFloat(volatile Word& home, long double value) {
    *reinterpret_cast<volatile Scalar*>(&home) = static_cast<float>(value);
}
float FloatAt(volatile Word* words, unsigned index) {
    return std::bit_cast<float>(static_cast<unsigned>(words[index]));
}
template<class T = void> T* PointerAt(volatile Word* words, unsigned index) {
    return reinterpret_cast<T*>(static_cast<unsigned>(words[index]));
}
float SurfaceLimit() {
    return *reinterpret_cast<const volatile Scalar*>(NFS_AT(data_008F8760));
}
float SurfaceReach() {
    return *reinterpret_cast<const volatile Scalar*>(NFS_AT(sharedFloatNegative0p75));
}
}

// The collision-facing interface resolves one rigid body and takes three
// distinct callback snapshots. Its two native callers use different dot order.
struct CarEffects::SurfaceFrame {
    float side[3];
    float axis[3];
    float size[3];
    float position[3];
    volatile float point[3];

    bool Gather(CarEffects* owner) {
        void* control = owner->effectInterface;
        if (control == nullptr || Callback<Count>(control, 0x4c)(control) <= 2)
            return false;
        void* holder = BodyOwner(owner);
        void* body = Callback<Object>(holder, 0x54)(holder);
        Callback<FillVector>(body, 0x34)(body, side);
        Callback<FillVector>(body, 0x3c)(body, axis);
        Callback<FillVector>(body, 0x4c)(body, size);
        body_ = body;
        return true;
    }
    void ReadPosition() {
        const float* source = Callback<Position>(body_, 0x20)(body_);
        auto* words = reinterpret_cast<const volatile Word*>(source);
        auto* snapshot = reinterpret_cast<volatile Word*>(position);
        snapshot[0] = words[0];
        snapshot[1] = words[1];
        snapshot[2] = words[2];
    }
    void MoveToSurface(volatile Word& reachHome) {
        const long double down = -static_cast<long double>(size[1]);
        long double x = static_cast<long double>(axis[0]) * down + position[0];
        point[1] = static_cast<float>(static_cast<long double>(axis[1]) * down + position[1]);
        point[2] = static_cast<float>(static_cast<long double>(axis[2]) * down + position[2]);
        asm volatile("" : "+t"(x) : : "memory");
        StoreFloat(reachHome, static_cast<long double>(size[2]) * SurfaceReach());
        const auto& reach = *reinterpret_cast<const volatile Scalar*>(&reachHome);
        point[0] = static_cast<float>(static_cast<long double>(side[0]) * reach + x);
        point[1] = static_cast<float>(static_cast<long double>(side[1]) * reach + point[1]);
        point[2] = static_cast<float>(static_cast<long double>(side[2]) * reach + point[2]);
    }
private:
    void* body_;
};

unsigned char CarEffects::SurfaceImpactIncoming(CarEffects* owner, volatile unsigned* homes) {
    auto* words = reinterpret_cast<volatile Word*>(homes);
    const float* heading = PointerAt<const float>(words, 4);
    asm volatile("" : "+r"(heading) : : "memory");
    SurfaceFrame frame;
    if (frame.Gather(owner)) {
        const long double facing =
            (static_cast<long double>(frame.axis[1]) * Value(heading[1]) +
             static_cast<long double>(frame.axis[0]) * Value(heading[0])) +
            static_cast<long double>(frame.axis[2]) * Value(heading[2]);
        if (facing > SurfaceLimit()) {
            frame.ReadPosition();
            const float* velocity = PointerAt<const float>(words, 3);
            void* context = PointerAt(words, 0);
            asm volatile("" : "+r"(velocity), "+r"(context) : : "memory");
            frame.MoveToSurface(words[4]);
            long double along =
                (static_cast<long double>(Value(velocity[1])) * Value(heading[1]) +
                 static_cast<long double>(Value(velocity[2])) * Value(heading[2])) +
                static_cast<long double>(Value(velocity[0])) * Value(heading[0]);
            volatile float amount;
            // Native FCHS completes before the first F32 amount publication.
            asm volatile("fchs; fstps %0" : "=m"(amount) : "t"(along) : "st", "memory");
            return Effects::EmitImpact(owner, context, amount,
                const_cast<const float*>(frame.point), velocity, heading, 0x31047ebc, nullptr);
        }
    }
    const float* velocity = PointerAt<const float>(words, 3);
    const void* origin = PointerAt<const void>(words, 2);
    float amount = FloatAt(words, 1);
    void* context = PointerAt(words, 0);
    return Effects::EmitImpact(owner, context, amount, origin, velocity, heading, 0xd9c6cdfd, nullptr);
}
unsigned char CarEffects::SurfaceContinuousIncoming(CarEffects* owner, volatile unsigned* homes) {
    auto* words = reinterpret_cast<volatile Word*>(homes);
    const float* heading = PointerAt<const float>(words, 3);
    asm volatile("" : "+r"(heading) : : "memory");
    SurfaceFrame frame;
    void* origin;
    unsigned key;
    if (frame.Gather(owner) &&
        ((static_cast<long double>(frame.axis[1]) * Value(heading[1]) +
          static_cast<long double>(frame.axis[2]) * Value(heading[2])) +
          static_cast<long double>(frame.axis[0]) * Value(heading[0])) > SurfaceLimit()) {
        frame.ReadPosition();
        frame.MoveToSurface(words[3]);
        origin = const_cast<float*>(frame.point);
        key = 0xfc03ad6a;
    } else {
        origin = PointerAt(words, 1);
        key = 0xdb823931;
    }
    const float* velocity = PointerAt<const float>(words, 2);
    void* context = PointerAt(words, 0);
    return Effects::EmitContinuous(owner, context, origin, velocity, heading, key, nullptr);
}

// Each branch owns a separate native CollectionHandle credit. The incoming
// collision word is scratch only in the first branch, after ESI held the event.
struct CarEffects::CollisionFilter {
    void* listener;
    EffectCollision* event;
    volatile Word* incoming;
    attrib::CollectionHandle surface;
    bool reverse;
    volatile bool owned = false;
    unsigned char taken = 0;

    static void Release(void* payload) {
        auto& state = *static_cast<CollisionFilter*>(payload);
        if (!state.owned) return;
        state.owned = false;
        state.surface.Release();
    }
    static void Dispatch(void* payload) {
        auto& state = *static_cast<CollisionFilter*>(payload);
        auto* event = state.event;
        const unsigned surfaceKey = state.reverse ? event->reverseSurfaceKey : event->surfaceKey;
        attrib::CollectionHandle::BindSurfaceOrFallback(&state.surface, reinterpret_cast<attrib::Collection*>(surfaceKey));
        float length;
        void* lookup;
        auto* velocity = reinterpret_cast<const float*>(event->normal);
        if (!state.reverse) {
            const long double z = Value(velocity[2]);
            const long double y = Value(velocity[1]);
            const long double x = Value(velocity[0]);
            state.owned = true;
            asm volatile("" : : : "memory");
            StoreFloat(*state.incoming, (x * x + y * y) + z * z);
            long double root = math::SquareRootRaw(FloatAt(state.incoming, 0));
            lookup = event->otherObject;
            asm volatile("" : "+t"(root), "+r"(lookup) : : "memory");
            StoreFloat(*state.incoming, root);
            length = FloatAt(state.incoming, 0);
        } else {
            lookup = event->reverseObject;
            asm volatile("" : "+r"(lookup) : : "memory");
            state.owned = true;
            volatile float rounded = static_cast<float>(math::LengthOf_410180(velocity));
            length = rounded;
        }
        state.taken = Effects::EmitImpact(
            static_cast<unsigned char*>(state.listener) - 0x48,
            &state.surface, length, event, velocity,
            reinterpret_cast<const float*>(event->pointWords), 0xd177bdaa, lookup);
    }
};
void CarEffects::FilterCollisionIncoming(void* listener, volatile unsigned* homes) {
    auto* incoming = reinterpret_cast<volatile Word*>(homes);
    auto* event = PointerAt<EffectCollision>(incoming, 0);
    const unsigned kind = event->kind;
    auto* ownerLink = *reinterpret_cast<Pointer volatile*>(static_cast<unsigned char*>(listener) - 0x14);
    void* owner = *reinterpret_cast<Pointer volatile*>(static_cast<unsigned char*>(ownerLink) + 8);
    bool reverse;
    if ((kind & 0x10) && event->reverseObject == owner) reverse = false;
    else if ((kind & 0x40) && event->otherObject == owner) reverse = true;
    else {
        HandleCarEffectCollision(static_cast<CollisionListener*>(listener), event);
        return;
    }
    CollisionFilter state;
    state.listener = listener;
    state.event = event;
    state.incoming = incoming;
    state.reverse = reverse;
    platform::RunWithRuntimeCleanup(CollisionFilter::Dispatch, CollisionFilter::Release, &state);
    if (!state.taken) HandleCarEffectCollision(static_cast<CollisionListener*>(listener), event);
}

__attribute__((naked, noipa)) unsigned char NFS_THISCALL CarEffects::SurfaceImpact(void*, void*, float, const void*, const float*, const float*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[target]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $20\n\t"
        : : [target] "i"(&CarEffects::SurfaceImpactIncoming) : "eax", "ecx", "edx", "cc", "memory");
}

__attribute__((naked, noipa)) unsigned char NFS_THISCALL CarEffects::SurfaceContinuous(void*, void*, void*, const float*, const float*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[target]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16\n\t"
        : : [target] "i"(&CarEffects::SurfaceContinuousIncoming) : "eax", "ecx", "edx", "cc", "memory");
}

__attribute__((naked, noipa)) void NFS_THISCALL CarEffects::FilterCollision(void*, void*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[target]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4\n\t"
        : : [target] "i"(&CarEffects::FilterCollisionIncoming) : "eax", "ecx", "edx", "cc", "memory");
}

unsigned char NFS_THISCALL CarEffects::DispatchContinuous7100960C(
    void* owner, void* context, void* origin, const float* velocity, const float* heading) {
    return Effects::EmitContinuous(owner, context, origin, velocity, heading, 0x7100960c, nullptr);
}
unsigned char NFS_THISCALL CarEffects::DispatchContinuousDB823931(
    void* owner, void* context, void* origin, const float* velocity, const float* heading) {
    return Effects::EmitContinuous(owner, context, origin, velocity, heading, 0xdb823931, nullptr);
}
unsigned char NFS_THISCALL CarEffects::DispatchContinuousDACB1C11(
    void* owner, void* context, void* origin, const float* velocity, const float* heading, void* lookup) {
    return Effects::EmitContinuous(owner, context, origin, velocity, heading, 0xdacb1c11, lookup);
}
unsigned char NFS_THISCALL CarEffects::DispatchImpactE3167336(
    void* owner, void* context, unsigned amount, const void* origin, const float* velocity, const float* heading) {
    return Effects::EmitImpact(owner, context, std::bit_cast<float>(amount), origin, velocity, heading, 0xe3167336, nullptr);
}
unsigned char NFS_THISCALL CarEffects::DispatchImpactD9C6CDFD(
    void* owner, void* context, unsigned amount, const void* origin, const float* velocity, const float* heading) {
    return Effects::EmitImpact(owner, context, std::bit_cast<float>(amount), origin, velocity, heading, 0xd9c6cdfd, nullptr);
}
unsigned char NFS_THISCALL CarEffects::DispatchImpact18915735(
    void* owner, void* context, unsigned amount, const void* origin, const float* velocity, const float* heading, void* lookup) {
    return Effects::EmitImpact(owner, context, std::bit_cast<float>(amount), origin, velocity, heading, 0x18915735, lookup);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a7d00, nfs::car::CarEffects::DispatchContinuous7100960C);
NFS_DIAGNOSTIC_CODE(0x006a7d00, nfs::car::CarEffects::DispatchContinuous7100960C);
NFS_BIND_CODE(0x006a7d30, nfs::car::CarEffects::DispatchImpactE3167336);
NFS_DIAGNOSTIC_CODE(0x006a7d30, nfs::car::CarEffects::DispatchImpactE3167336);
NFS_BIND_CODE(0x006a7d60, nfs::car::CarEffects::DispatchContinuousDACB1C11);
NFS_DIAGNOSTIC_CODE(0x006a7d60, nfs::car::CarEffects::DispatchContinuousDACB1C11);
NFS_BIND_CODE(0x006a7d90, nfs::car::CarEffects::DispatchImpact18915735);
NFS_DIAGNOSTIC_CODE(0x006a7d90, nfs::car::CarEffects::DispatchImpact18915735);
NFS_BIND_CODE(0x006a7dc0, nfs::car::CarEffects::DispatchContinuousDB823931);
NFS_DIAGNOSTIC_CODE(0x006a7dc0, nfs::car::CarEffects::DispatchContinuousDB823931);
NFS_BIND_CODE(0x006a7df0, nfs::car::CarEffects::DispatchImpactD9C6CDFD);
NFS_DIAGNOSTIC_CODE(0x006a7df0, nfs::car::CarEffects::DispatchImpactD9C6CDFD);
NFS_BIND_CODE(0x006a7f70, nfs::car::CarEffects::SurfaceImpact);
NFS_DIAGNOSTIC_CODE(0x006a7f70, nfs::car::CarEffects::SurfaceImpact);
NFS_BIND_CODE(0x006a80f0, nfs::car::CarEffects::SurfaceContinuous);
NFS_DIAGNOSTIC_CODE(0x006a80f0, nfs::car::CarEffects::SurfaceContinuous);
NFS_BIND_CODE(0x006a83b0, nfs::car::CarEffects::FilterCollision);
NFS_DIAGNOSTIC_CODE(0x006a83b0, nfs::car::CarEffects::FilterCollision);
