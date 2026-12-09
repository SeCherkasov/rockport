#include "game/sim/registered_interface.h"
#include "game/sim/object_lists.h"
#include "game/car/vehicles/pvehicle.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/car/physics/physicsobject.h"
#include "game/sim/object.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
float Dot3(const float* left, const float* right);
}

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}


namespace nfs::array {
struct Reserve_6749e0;
template <unsigned Inner, class T>
bool NFS_THISCALL ClaimKey(void* self, unsigned key);
}

namespace nfs::car {
using ::nfs::sim::RegisteredInterface;
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

inline unsigned MessageId(const void* message) {
    return *static_cast<const unsigned*>(message);
}

inline unsigned Guard(unsigned address) {
    return *reinterpret_cast<const unsigned*>(address);
}

inline void* BindIn(void* map, unsigned key) {
    return nfs::stl::SortedFindValue8(map, key);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    unsigned char* const vtable = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(vtable + offset);
}

using StepFn = void* NFS_THISCALL(void* self);
using ByteFn = void NFS_THISCALL(void* self, unsigned value);
using FloatFn = void NFS_THISCALL(void* self, float value);
using ReadFloatFn = float NFS_THISCALL(void* self);
using Dot3Fn = decltype(::nfs::math::Dot3);

}  // namespace

// 0x0067EED0: full owner, one borrowed message word.
// The id is captured only after the base handler returns.
void NFS_THISCALL PVehicle::OnBehaviorChanged(void* self, const void* message) {
    auto* const pvehicle = static_cast<::nfs::car::PVehicle*>(self);
    static_cast<::nfs::car::PhysicsObject*>(self)->OnBehaviorChanged(message);

    void* const store = static_cast<unsigned char*>(self) + 0x2c;
    const unsigned id = MessageId(message);

    if (id == Guard(NFS_AT_INT(bss_0092C5F0))) {
        At<void*>(self, 0x100) = BindIn(At<void*>(self, 0x30),
                                        CodeAddress(0x403700));
        return;
    }
    if (id == Guard(NFS_AT_INT(bss_009261B8))) {
        pvehicle->field_e8 = BindIn(At<void*>(self, 0x30),
                                       CodeAddress(0x403f90));
        return;
    }
    if (id == Guard(NFS_AT_INT(bss_0092C5E0))) {
        void* const made = BindIn(At<void*>(self, 0x30), CodeAddress(0x4039c0));
        At<void*>(self, 0xec) = made;
        if (made != nullptr) {
            Slot<ByteFn>(made, 0x18)(made, At<unsigned char>(self, 0x15c));
        }
        At<void*>(self, 0x104) = BindIn(At<void*>(self, 0x30),
                                        CodeAddress(0x4040d0));
        return;
    }
    if (id == Guard(NFS_AT_INT(bss_0092C590))) {
        At<void*>(self, 0x108) = BindIn(At<void*>(self, 0x30),
                                        CodeAddress(0x404ff0));
        return;
    }
    if (id == Guard(NFS_AT_INT(bss_0092C568))) {
        static_cast<RegisteredInterface*>(store)->FindAndPublish(
            RegisteredInterface::Kind::Audible, &At<void*>(self, 0x10c));
        return;
    }
    if (id == Guard(NFS_AT_INT(bss_0092C658))) {
        RefreshSuspensionBehavior(self, store);
        return;
    }
    if (id == Guard(NFS_AT_INT(bss_0092C5A0))) {
        RefreshPowertrainBehavior(self, store);
        return;
    }
    if (id == Guard(NFS_AT_INT(bss_0092C618))) {
        static_cast<RegisteredInterface*>(store)->FindAndPublish(
            RegisteredInterface::Kind::Damageable, &At<void*>(self, 0xf8));
    }
}

void PVehicle::RefreshSuspensionBehavior(void* self, void* store) {
    if (static_cast<RegisteredInterface*>(store)->FindAndPublish(
            RegisteredInterface::Kind::Suspension, &At<void*>(self, 0xf0)) == 0) {
        return;
    }
    if (At<void*>(self, 0xec) == nullptr) {
        return;
    }
    void* const walker = Slot<StepFn>(store, 0x54)(store);
    void* const target = At<void*>(self, 0xec);
    void* const right = Slot<StepFn>(walker, 0x24)(walker);
    void* const left = Slot<StepFn>(target, 0x98)(target);
    const float value = ::nfs::Named<Dot3Fn>(&::nfs::math::Dot3)(
        static_cast<const float*>(left),
                                        static_cast<const float*>(right));
    void* const sink = At<void*>(self, 0xf0);
    Slot<FloatFn>(sink, 0x70)(sink, value);
    return;
}

void PVehicle::RefreshPowertrainBehavior(void* self, void* store) {
    static_cast<RegisteredInterface*>(store)->FindAndPublish(
        RegisteredInterface::Kind::Transmission, &At<void*>(self, 0xfc));
    if (static_cast<RegisteredInterface*>(store)->FindAndPublish(
            RegisteredInterface::Kind::Engine, &At<void*>(self, 0xf4)) == 0) {
        return;
    }
    // The vtable is captured before the read, because the original keeps
    // it in ebp across the call and uses that copy for the write.
    void* const source = At<void*>(self, 0xf4);
    FloatFn* const write = Slot<FloatFn>(source, 0x30);
    const float held = Slot<ReadFloatFn>(source, 0x1c)(source);
    write(At<void*>(self, 0xf4), At<float>(self, 0x14c) - held);

    if (At<void*>(self, 0xec) == nullptr) {
        return;
    }
    void* const walker = Slot<StepFn>(store, 0x54)(store);
    void* const target = At<void*>(self, 0xec);
    void* const right = Slot<StepFn>(walker, 0x24)(walker);
    void* const left = Slot<StepFn>(target, 0x98)(target);
    const float value = ::nfs::Named<Dot3Fn>(&::nfs::math::Dot3)(
        static_cast<const float*>(left),
                                        static_cast<const float*>(right));
    void* const sink = At<void*>(self, 0xf4);
    Slot<FloatFn>(sink, 0x18)(sink, value);
    return;
}

// 0x006851D0: the received physics interface is at owner +0x2C.
// Detach: give the key back to the pool at 0x00934D90, drop whatever is held
// at +0x5C, post two messages to the object this one is embedded in, and clear
// the low bit of the word at +0x168. The two message ids are words in .data
// and are read through their addresses.
void NFS_THISCALL PVehicle::Kill(void* self) {
    using PostFn = void NFS_THISCALL(void* self, const unsigned* message);

    unsigned char* const base = static_cast<unsigned char*>(self) - 0x2c;
    At<unsigned char>(self, 0x1c) = 1;
    nfs::array::ClaimKey<0x510u, nfs::array::Reserve_6749e0>(
        &::nfs::sim::VehicleListStorage(),
        reinterpret_cast<unsigned>(base));

    void* const held = At<void*>(self, 0x5c);
    if (held != nullptr) {
        reinterpret_cast<::nfs::sim::SimObject*>(base)->CloseService(held);
        At<void*>(self, 0x5c) = nullptr;
    }

    unsigned message = *reinterpret_cast<const unsigned*>(NFS_AT_INT(bss_0092C590));
    ::nfs::CodeAt<PostFn>(0x00684ae0u)(base, &message);
    message = *reinterpret_cast<const unsigned*>(NFS_AT_INT(bss_0092C568));
    ::nfs::CodeAt<PostFn>(0x00684ae0u)(base, &message);

    At<unsigned>(self, 0x168) &= 0xfffffffeu;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067eed0, nfs::car::PVehicle::OnBehaviorChanged);
NFS_DIAGNOSTIC_CODE(0x0067eed0, nfs::car::PVehicle::OnBehaviorChanged);
NFS_BIND_CODE(0x006851d0, nfs::car::PVehicle::Kill);
NFS_DIAGNOSTIC_CODE(0x006851d0, nfs::car::PVehicle::Kill);
