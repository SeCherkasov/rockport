#pragma once

#include "game/car/effects/effects.h"

namespace nfs::car {

// The Effects prefix owns the resources; CarEffects adds the resolved body interface.
struct __attribute__((may_alias)) CarEffects {
    static void* NFS_THISCALL ConstructEntry(void* storage, void* parameters);
    static void NFS_THISCALL BehaviorChangedEntry(CarEffects*, const void* message)
        __attribute__((force_align_arg_pointer, noipa));
    static void* NFS_THISCALL DeleteEntry(void* storage, unsigned flags);
    static void* NFS_THISCALL DeleteInterfaceEntry(void* storage, unsigned flags);
    static void* DeleteIncoming(CarEffects*, const volatile unsigned char* flags);

    // Collision and surface dispatch entries retain the original incoming homes.
    static unsigned char NFS_THISCALL SurfaceImpact(
        void*, void* context, float amount, const void* origin,
        const float* velocity, const float* heading);
    static unsigned char NFS_THISCALL SurfaceContinuous(
        void*, void* context, void* origin, const float* velocity, const float* heading);
    static void NFS_THISCALL FilterCollision(void* listener, void* collision);
    static unsigned char SurfaceImpactIncoming(CarEffects*, volatile unsigned*);
    static unsigned char SurfaceContinuousIncoming(CarEffects*, volatile unsigned*);
    static void FilterCollisionIncoming(void* listener, volatile unsigned*);

    static unsigned char NFS_THISCALL DispatchContinuous7100960C(
        void*, void*, void*, const float*, const float*);
    static unsigned char NFS_THISCALL DispatchContinuousDB823931(
        void*, void*, void*, const float*, const float*);
    static unsigned char NFS_THISCALL DispatchContinuousDACB1C11(
        void*, void*, void*, const float*, const float*, void*);
    static unsigned char NFS_THISCALL DispatchImpactE3167336(
        void*, void*, unsigned amount, const void*, const float*, const float*);
    static unsigned char NFS_THISCALL DispatchImpactD9C6CDFD(
        void*, void*, unsigned amount, const void*, const float*, const float*);
    static unsigned char NFS_THISCALL DispatchImpact18915735(
        void*, void*, unsigned amount, const void*, const float*, const float*, void*);

    Effects base;
    void* volatile effectInterface;

private:
    struct Construction;
    struct SurfaceFrame;
    struct CollisionFilter;
};
static_assert(offsetof(CarEffects, effectInterface) == 0xec);
static_assert(sizeof(CarEffects) == 0xf0);

}  // namespace nfs::car
