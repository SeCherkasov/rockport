#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/physics/rbvehicle.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
template <class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template <class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const* const table = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Fn*>(table[offset / 4]);
}
using BoolSlotFn = bool NFS_THISCALL(void* object);
using UnsignedSlotFn = unsigned NFS_THISCALL(void* object);
using KindSlotFn = int NFS_THISCALL(void* self);
using SkipSlotFn = unsigned char NFS_THISCALL(void* self);
using AxisSlotFn = const float* NFS_THISCALL(void* self);
using OwnerSlotFn = void* NFS_THISCALL(void* self);
using AskSlotFn = unsigned char NFS_THISCALL(void* self);
}

// The two physical vetoes remain ordered and retain the double indirection.
bool RBVehicle::PassesGroundCollisionFlags() {
    auto* const rbvehicle = this;
    if (At<unsigned char>(rbvehicle->field_84, 0xfc) != 0) {
        return false;
    }
    // Two dereferences, not one: `mov ecx,[esi+0x78]; mov edx,[ecx]; mov al,
    // [edx+0x5d]`. The word at this+0x78 holds a pointer to an object, and the
    // byte is read out of what that object's first word points at.
    if (At<unsigned char>(At<void*>(rbvehicle->field_78, 0x00), 0x5d) != 0) {
        return false;
    }
    return true;
}

// All wide squared-length arithmetic and both threshold comparisons stay
// in this stage; only the completed bool decision crosses its boundary.
bool RBVehicle::PassesWorldMotionGate() {
    void* const self = this;
    auto* const rbvehicle = this;
    void* const mode = At<void*>(self, 0x138);
    const int kind = reinterpret_cast<KindSlotFn*>(
        (*reinterpret_cast<void***>(mode))[22])(mode);

    if (kind == 1) {
        void* const state = &rbvehicle->field_50;
        const unsigned char skip = reinterpret_cast<SkipSlotFn*>(
            (*reinterpret_cast<void***>(state))[16])(state);
        if (skip == 0) {
            void* const mover = &rbvehicle->field_48;
            const float* const axis = reinterpret_cast<AxisSlotFn*>(
                (*reinterpret_cast<void***>(mover))[9])(mover);

            const long double length =
                static_cast<long double>(axis[0]) * axis[0] +
                static_cast<long double>(axis[1]) * axis[1] +
                static_cast<long double>(axis[2]) * axis[2];

            if (length < NFS_OBJ(earlySharedFloatFour, .four)) {
                if ((At<unsigned char>(self, 0x15c) & 3) != 0) {
                    return false;
                }
            } else if (length < NFS_OBJ(rdata_008911A0, .field_00)) {
                if ((At<unsigned char>(self, 0x15c) & 1) != 0) {
                    return false;
                }
            }
        }
    }

    return true;
}

// Original69AF50: full RBVehicle ECX, no words, AL bool, RET0. In particular,
// an initial false reply does not itself reject the final two vetoes.
__attribute__((force_align_arg_pointer))
bool NFS_THISCALL RBVehicle::CanCollideWithGround(RBVehicle* self) {
    auto* const rbvehicle = self;
    void* const first = reinterpret_cast<unsigned char*>(self) + 0x48;
    void* const member = Slot<void* NFS_THISCALL(void*)>(first, 0x04)(first);

    bool settled = Slot<BoolSlotFn>(member, 0x24)(member);
    if (!settled) {
        void* const holder = At<void*>(self, 0x13c);
        if (holder != nullptr) {
            const unsigned wanted = Slot<UnsignedSlotFn>(holder, 0x4c)(holder);
            const unsigned have = Slot<UnsignedSlotFn>(holder, 0x08)(holder);
            if (wanted == have) {
                void* const again = At<void*>(self, 0x13c);
                if (Slot<UnsignedSlotFn>(again, 0x08)(again) > 2u) {
                    void* const second =
                        reinterpret_cast<unsigned char*>(self) + 0x50;
                    settled = Slot<BoolSlotFn>(second, 0x48)(second);
                    if (!settled) {
                        return false;
                    }
                }
            }
        }
    }

    return rbvehicle->PassesGroundCollisionFlags();
}

// Original69B030: full RBVehicle ECX, no words, AL bool, RET0. The owner
// accepts before any of the three later vetoes; no full EAX reply is claimed.
__attribute__((force_align_arg_pointer))
bool NFS_THISCALL RBVehicle::CanCollideWithWorld(RBVehicle* self) {
    auto* const rbvehicle = self;
    if (!rbvehicle->PassesWorldMotionGate()) return false;

    void* const mover = &rbvehicle->field_48;
    void* const owner = reinterpret_cast<OwnerSlotFn*>(
        (*reinterpret_cast<void***>(mover))[1])(mover);
    if (reinterpret_cast<AskSlotFn*>((*reinterpret_cast<void***>(owner))[9])(
            owner) != 0) {
        return true;
    }

    void* const through = rbvehicle->field_78;
    if (((At<unsigned char>(At<void*>(through, 0), 0x1c) >> 6) & 1) == 0) {
        return false;
    }
    if (At<unsigned char>(rbvehicle->field_84, 0xfe) != 0) {
        return false;
    }
    void* const state = &rbvehicle->field_50;
    if (reinterpret_cast<AskSlotFn*>((*reinterpret_cast<void***>(state))[13])(
            state) != 0) {
        return false;
    }
    return rbvehicle->field_11c != 0;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069af50, nfs::car::RBVehicle::CanCollideWithGround);
NFS_DIAGNOSTIC_CODE(0x0069af50, nfs::car::RBVehicle::CanCollideWithGround);
NFS_BIND_CODE(0x0069b030, nfs::car::RBVehicle::CanCollideWithWorld);
NFS_DIAGNOSTIC_CODE(0x0069b030, nfs::car::RBVehicle::CanCollideWithWorld);
