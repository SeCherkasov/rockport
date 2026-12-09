#include "core/hook.h"
#include "core/original.h"
#include "game/car/vehicles/pvehicle.h"

// SetSpeed, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

namespace {

// Slot 0x98 of the member at +0x40 -- thiscall, nothing: the forward
// vector.
using ForwardFn = const float* NFS_THISCALL(void* self);
// Slot 0x54 of the object 0x80 below -- thiscall, nothing: the rigid
// body; its slot 0x60 takes a velocity by pointer.
using RigidBodyFn = void* NFS_THISCALL(void* self);
using SetVelocityFn = void NFS_THISCALL(void* self, const float* v);
// Slots taking the speed as one stack float.
using SetInterfaceSpeedFn = void NFS_THISCALL(void* self, float speed);
// Slot 0x4 of the member at +0x58 -- thiscall, nothing.
using InnerFn = void* NFS_THISCALL(void* self);

}  // namespace

// 0x00670210, 189 bytes. PVehicle::SetSpeed: store the speed at +0x70
// and clear +0xB4 and +0xB8; with a member at +0x40 the body gets the
// forward vector scaled by the speed (each product rounded), then the
// members at +0x44 (slot 0x70) and +0x48 (slot 0x18) and the inner
// object of +0x58 (slot 0x94) get the speed, around UpdateSpeed on the
// object 0xAC below. thiscall, `ret 0x4`.
void NFS_THISCALL PVehicle::SetSpeed(void* self, float speed) {
    // self is the subobject at +0xAC; the object starts 0xAC below.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    vehicle->signedSpeed = speed;
    vehicle->field_160 = 0u;
    vehicle->field_164 = 0u;
    void* const drive = vehicle->field_ec;
    if (drive == nullptr) {
        return;
    }
    const float* const forward =
        Slot<ForwardFn>(drive, 0x98)(drive);
    float velocity[3];
    velocity[0] = static_cast<float>(
        static_cast<long double>(speed) * forward[0]);
    velocity[1] = static_cast<float>(
        static_cast<long double>(speed) * forward[1]);
    velocity[2] = static_cast<float>(
        static_cast<long double>(speed) * forward[2]);
    void* const bodyInterface = static_cast<unsigned char*>(self) - 0x80;
    void* const rigid = Slot<RigidBodyFn>(bodyInterface, 0x54)(bodyInterface);
    Slot<SetVelocityFn>(rigid, 0x60)(rigid, velocity);
    void* const engine = vehicle->field_f0;
    if (engine != nullptr) {
        Slot<SetInterfaceSpeedFn>(engine, 0x70)(engine, speed);
    }
    void* const transmission = vehicle->field_f4;
    if (transmission != nullptr) {
        Slot<SetInterfaceSpeedFn>(transmission, 0x18)(transmission, speed);
    }
    PVehicle::UpdateSpeed(static_cast<unsigned char*>(self) - 0xAC);
    void* const holder = vehicle->field_104;
    if (holder == nullptr) {
        return;
    }
    if (Slot<InnerFn>(holder, 0x4)(holder) == nullptr) {
        return;
    }
    void* const again = vehicle->field_104;
    void* const inner = Slot<InnerFn>(again, 0x4)(again);
    Slot<SetInterfaceSpeedFn>(inner, 0x94)(inner, speed);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00670210, nfs::car::PVehicle::SetSpeed);
NFS_DIAGNOSTIC_CODE(0x00670210, nfs::car::PVehicle::SetSpeed);
