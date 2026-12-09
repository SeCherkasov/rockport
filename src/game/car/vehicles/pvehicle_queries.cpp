#include "game/car/vehicles/pvehicle.h"

#include "core/hook.h"
#include "core/original.h"


// Queries of the movement interface at PVehicle+0xAC.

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

// 0x00688030, 17 bytes. Slot 2. The interface at +0xAC of the vehicle
// turned into the one at +0x2C: null when this - 0xAC is null, else
// this - 0x80. Thiscall, bare `ret`.
void* NFS_THISCALL PVehicle::GetBodyInterface(void* self) {
    const unsigned at = reinterpret_cast<unsigned>(self);
    if (at - 0xacu == 0u) {
        return nullptr;
    }
    return reinterpret_cast<void*>(at - 0x80u);
}

// 0x00688050, 17 bytes. Keep this second native cast entry with the same algorithm.
// Thiscall, bare `ret`.
void* NFS_THISCALL PVehicle::GetBodyInterfaceAlias(void* self) {
    const unsigned at = reinterpret_cast<unsigned>(self);
    if (at - 0xacu == 0u) {
        return nullptr;
    }
    return reinterpret_cast<void*>(at - 0x80u);
}

// 0x00688100, 12 bytes. Slot 16. Bit 1 of +0xE8 as 0 or 1. Thiscall,
// bare `ret`.
unsigned NFS_THISCALL PVehicle::GetInterfaceFlagBit1(void* self) {
    return (At<unsigned>(self, 0xe8) >> 1) & 1u;
}

// 0x00688170, 17 bytes. Slot 31. The rigid body at +0x4C answers through
// its slot +0x18 (tail jump); without one, 0 (eax is the null pointer, al
// cleared). Thiscall, bare `ret`.
using Destroyed688170Fn = unsigned NFS_THISCALL(void* self);

unsigned NFS_THISCALL PVehicle::IsDestroyed(void* self) {
    // self is the subobject at +0xAC; the object starts 0xAC below.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    void* const body = vehicle->field_f8;
    if (body == nullptr) {
        return 0u;
    }
    return Slot<Destroyed688170Fn>(body, 0x18)(body);
}

// 0x006881C0, 19 bytes. Slot 39. 1 when +0x9C shares a bit with the mask,
// else 0 (neg; sbb; neg). Thiscall, `ret 4`.
unsigned NFS_THISCALL PVehicle::HasAnyFlags(void* self, unsigned mask) {
    return (At<unsigned>(self, 0x9c) & mask) != 0u ? 1u : 0u;
}



unsigned NFS_THISCALL PVehicleField144Entry(const void* face) {
    static_assert(offsetof(PVehicle, field_144) - 0xac == 0x98);
    const auto* owner = reinterpret_cast<const PVehicle*>(
        static_cast<const unsigned char*>(face) - 0xac);
    return owner->field_144;
}

unsigned NFS_THISCALL PVehicleField18cEntry(const void* face) {
    static_assert(offsetof(PVehicle, field_18c) - 0xac == 0xe0);
    const auto* owner = reinterpret_cast<const PVehicle*>(
        static_cast<const unsigned char*>(face) - 0xac);
    return owner->field_18c;
}

unsigned NFS_THISCALL PVehicleHasModeEntry(const void* face) {
    constexpr unsigned faceOffset = 0xac;
    static_assert(offsetof(PVehicle, mode) - faceOffset == 0xac);
    const auto* const owner = reinterpret_cast<const PVehicle*>(
        static_cast<const unsigned char*>(face) - faceOffset);
    return owner->mode != 0u;
}

unsigned NFS_THISCALL PVehicleModeEntry(const void* face) {
    static_assert(offsetof(PVehicle, mode) - 0xac == 0xac);
    const auto* owner = reinterpret_cast<const PVehicle*>(
        static_cast<const unsigned char*>(face) - 0xac);
    return owner->mode;
}

unsigned NFS_THISCALL PVehicleField1a8Entry(const void* face) {
    static_assert(offsetof(PVehicle, field_1a8) - 0xac == 0xfc);
    const auto* owner = reinterpret_cast<const PVehicle*>(
        static_cast<const unsigned char*>(face) - 0xac);
    return owner->field_1a8;
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00688030, nfs::car::PVehicle::GetBodyInterface);
NFS_DIAGNOSTIC_CODE(0x00688030, nfs::car::PVehicle::GetBodyInterface);
NFS_BIND_CODE(0x00688050, nfs::car::PVehicle::GetBodyInterfaceAlias);
NFS_DIAGNOSTIC_CODE(0x00688050, nfs::car::PVehicle::GetBodyInterfaceAlias);
NFS_BIND_CODE(0x00688100, nfs::car::PVehicle::GetInterfaceFlagBit1);
NFS_DIAGNOSTIC_CODE(0x00688100, nfs::car::PVehicle::GetInterfaceFlagBit1);
NFS_BIND_CODE(0x00688170, nfs::car::PVehicle::IsDestroyed);
NFS_DIAGNOSTIC_CODE(0x00688170, nfs::car::PVehicle::IsDestroyed);
NFS_BIND_CODE(0x006881c0, nfs::car::PVehicle::HasAnyFlags);
NFS_DIAGNOSTIC_CODE(0x006881c0, nfs::car::PVehicle::HasAnyFlags);

NFS_BIND_CODE(0x006880c0, nfs::car::PVehicleField144Entry);
NFS_DIAGNOSTIC_CODE(0x006880c0, nfs::car::PVehicleField144Entry);
NFS_BIND_CODE(0x006880f0, nfs::car::PVehicleField18cEntry);
NFS_DIAGNOSTIC_CODE(0x006880f0, nfs::car::PVehicleField18cEntry);
NFS_BIND_CODE(0x00688200, nfs::car::PVehicleHasModeEntry);
NFS_DIAGNOSTIC_CODE(0x00688200, nfs::car::PVehicleHasModeEntry);
NFS_BIND_CODE(0x00688210, nfs::car::PVehicleModeEntry);
NFS_DIAGNOSTIC_CODE(0x00688210, nfs::car::PVehicleModeEntry);
NFS_BIND_CODE(0x00688220, nfs::car::PVehicleField1a8Entry);
NFS_DIAGNOSTIC_CODE(0x00688220, nfs::car::PVehicleField1a8Entry);
