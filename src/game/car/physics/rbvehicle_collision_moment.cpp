#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "game/car/physics/rbvehicle.h"
#include "game/car/physics/collision_frame.h"
#include "game/math/scalar/interval.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
template <class T>
T& At(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), static_cast<int>(offset));
}

using Collide68bd60GetFn = void* NFS_THISCALL(void* self);
using Collide68bd60FlagFn = unsigned char NFS_THISCALL(void* self);
using Collide68bd60VectorFn = const float* NFS_THISCALL(void* self);

}  // namespace

// Original68BD60: full RBVehicle in ECX, three words (first unread), RET0C.
// Both original exits forward the full DWORD from SetLocalCenter(487330).
// Original68C170 is an identical tail-JMP alias, not a pointer-return policy.
// Keep facing/ramp/product and their F32 slots in this single operation.
__attribute__((force_align_arg_pointer))
unsigned NFS_THISCALL RBVehicle::ModifyCollisionMoment(RBVehicle* self, unsigned,
                                         const void* contactIn,
                                         void* moment) {
    auto* const rbvehicle = self;
    void* const holder = rbvehicle->field_84;
    At<unsigned>(moment, 0xbc) = At<unsigned>(holder, 0x20);
    At<unsigned>(moment, 0xc0) = At<unsigned>(holder, 0x24);
    At<unsigned>(moment, 0xc4) = At<unsigned>(holder, 0x28);
    void* const face = reinterpret_cast<unsigned char*>(self) + 0x48;
    void* const inner = Slot<Collide68bd60GetFn>(face, 0x4)(face);
    if (Slot<Collide68bd60FlagFn>(inner, 0x24)(inner) == 0) {
        const unsigned centre[3] = {At<unsigned>(moment, 0x8c), 0u,
                                    At<unsigned>(moment, 0x94)};
        return static_cast<CollisionFrame*>(moment)->SetLocalCenter(centre);
    }
    void* const contact = const_cast<void*>(contactIn);
    void* const body = reinterpret_cast<unsigned char*>(self) + 0x50;
    const float* const up = Slot<Collide68bd60VectorFn>(body, 0x98)(body);
    const long double facing =
        -((static_cast<long double>(At<float>(contact, 0x14)) * up[2] +
           static_cast<long double>(At<float>(contact, 0x10)) * up[1]) +
          static_cast<long double>(At<float>(contact, 0xc)) * up[0]);
    volatile float facingSlot = static_cast<float>(facing);
    if (facing >= NFS_OBJ(sharedVehicleAndMathNegativeOne)) {
        const float* const along = Slot<Collide68bd60VectorFn>(face, 0x24)(face);
        const float against = static_cast<float>(
            -((static_cast<long double>(At<float>(contact, 0x14)) * along[2] +
               static_cast<long double>(At<float>(contact, 0x10)) * along[1]) +
              static_cast<long double>(At<float>(contact, 0xc)) * along[0]));
        volatile float rampSlot = static_cast<float>(
            ::nfs::math::ScalarInterval{0.0f, 5.0f}.ClampedPosition(against));
        const long double product =
            ::nfs::math::ScalarInterval{-1.0f, 1.0f}.ClampedPosition(facingSlot) *
            rampSlot;
        unsigned inertia[3] = {At<unsigned>(moment, 0x80), 0u,
                               At<unsigned>(moment, 0x88)};
        ::nfs::StoreWord(inertia, 4, static_cast<float>(
            (NFS_OBJ(sharedFloat8) * product +
             NFS_OBJ(sharedUnitAndBaseInterface, .unity)) *
            At<float>(moment, 0x84)));
        At<float>(moment, 0x10c) =
            static_cast<float>(product * NFS_OBJ(sharedFloatZero));
        static_cast<CollisionFrame*>(moment)->SetInertiaScale(inertia);
    }
    unsigned centre[3] = {At<unsigned>(moment, 0x8c), 0u,
                          At<unsigned>(moment, 0x94)};
    ::nfs::StoreWord(centre, 4, static_cast<float>(
        static_cast<long double>(At<float>(moment, 0x90)) *
        NFS_OBJ(sharedFloatZero)));
    return static_cast<CollisionFrame*>(moment)->SetLocalCenter(centre);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068bd60, nfs::car::RBVehicle::ModifyCollisionMoment);
NFS_DIAGNOSTIC_CODE(0x0068bd60, nfs::car::RBVehicle::ModifyCollisionMoment);
NFS_BIND_CODE(0x0068c170, nfs::car::RBVehicle::ModifyCollisionMoment);
NFS_DIAGNOSTIC_CODE(0x0068c170, nfs::car::RBVehicle::ModifyCollisionMoment);
