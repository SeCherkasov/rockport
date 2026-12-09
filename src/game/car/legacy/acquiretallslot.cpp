#include "core/field.h"
#include "core/original_data/location.h"
#include "game/car/original_data/objects.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/physics/rbvehicle.h"
#include "game/car/physics/vehicle_fallback_storage.h"

namespace nfs::car {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The take the three below share: a run of words, and the first clear one is
// the answer. That slot is filled with the block standing one stride per index
// into the arena -- the arena global when it has been set, and a fixed address
// when it has not. Two runs stand in the game, and they differ in nothing but
// their five numbers, so the second is an instantiation and not a second body:
// 0x009384B0 by ninety-six of sixty-four bytes against 0x009383B0 by sixty-four
// of a hundred and seventy-six.
template <auto Table, auto Arena, class Slot, unsigned Count>
unsigned* TakeFirstFreeSlot(Slot (&fallback)[Count]) {
    for (unsigned index = 0u; index < Count; ++index) {
        unsigned* const slot = reinterpret_cast<unsigned*>(Table.Address()) + index;
        if (*slot != 0u) {
            continue;
        }
        const unsigned arena = Global<unsigned>(Arena.Address());
        *slot = index * sizeof(Slot) + (arena != 0u ? arena : reinterpret_cast<unsigned>(fallback));
        return slot;
    }
    return nullptr;
}

}  // namespace

// 0x00695A10 and 0x006959D0 before it. The slot itself.
void* AcquireArenaSlot_695a10() {
    return TakeFirstFreeSlot<NFS_COPY_LOCATION(bss_009384B0), NFS_COPY_LOCATION(bss_0093839C)>(
        detail::compactVehicleFallbackRecords);
}

// 0x006959D0.
void* AcquireTallSlot_6959d0() {
    return TakeFirstFreeSlot<NFS_COPY_LOCATION(bss_009383B0), NFS_COPY_LOCATION(bss_009383A8)>(
        detail::rigidBodyFallbackRecords);
}

// 0x006A64B0. The same take, with the slot laid into the object rather than
// answered. The object is answered instead -- the original moves `this` into eax
// with its first instruction and never writes eax again.
void* NFS_THISCALL HoldArenaSlot_6a64b0(void* self) {
    At<unsigned*>(self, 0x0) = nullptr;
    At<unsigned*>(self, 0x0) =
        TakeFirstFreeSlot<NFS_COPY_LOCATION(bss_009384B0), NFS_COPY_LOCATION(bss_0093839C)>(
            detail::compactVehicleFallbackRecords);
    return self;
}

// 0x00697020. A flag bit at +0x1C of the record the object reaches through
// +0x28, and a word kept at +0xBC whichever way the flag went.
void NFS_THISCALL RigidBody_AttachedToWorld(void* self, bool set, unsigned value) {
    void* const record = At<void*>(At<void*>(self, 0x28), 0x0);
    if (set) {
        At<unsigned char>(record, 0x1c) |= 0x2u;
    } else {
        At<unsigned char>(record, 0x1c) &= 0xfdu;
    }
    At<unsigned>(self, 0xbc) = value;
}

// 0x00699F30. Three questions in a row, and the first two answer no by
// themselves: nothing held at +0x11C, or the byte at +0x100 of what +0x84 holds
// standing set. Otherwise the answer is the byte at +0x5D of the record the
// object reaches through +0x78 not being two.
bool NFS_THISCALL RigidBody_CanCollideWithObjects(void* self) {
    if (At<void*>(self, 0x11c) == nullptr) {
        return false;
    }
    if (At<unsigned char>(At<void*>(self, 0x84), 0x100) != 0u) {
        return false;
    }
    const void* const record = At<void*>(At<void*>(self, 0x78), 0x0);
    return At<unsigned char>(record, 0x5d) != 2u;
}

// 0x0069AB60. Two objects and the low bit of +0x1D of the record each reaches
// through +0x78. A clear flag at +0x170 of the first answers no outright;
// otherwise the answer is no only when both bits stand, which is to say the two
// are not allowed to meet.
bool NFS_THISCALL MayMeet_69ab60(void* self, const void* other) {
    auto* const vehicle = static_cast<RBVehicle*>(self);
    if (vehicle->field_170 == 0u) {
        return false;
    }
    const void* const mine = At<void*>(vehicle->field_78, 0x0);
    if ((At<unsigned char>(mine, 0x1d) & 0x1u) == 0u) {
        return true;
    }
    const void* const theirs = At<void*>(At<void*>(other, 0x78), 0x0);
    return (At<unsigned char>(theirs, 0x1d) & 0x1u) == 0u;
}

// 0x006B6510. One value read out of the record the object reaches through +0x18
// and laid into all three cells of the point handed in. The original keeps it on
// the coprocessor stack and writes the three copies out of the same slot, so the
// value the caller sees is the four-byte one; the point is answered as well.
void* NFS_THISCALL FillPointWithField_6b6510(void* self, void* point) {
    const void* const record = At<void*>(At<void*>(self, 0x18), 0x0);
    const float value = At<float>(record, 0x2c);
    At<float>(point, 0x0) = value;
    At<float>(point, 0x4) = value;
    At<float>(point, 0x8) = value;
    return point;
}

NFS_BIND_CODE(0x006959d0, nfs::car::AcquireTallSlot_6959d0);
NFS_DIAGNOSTIC_CODE(0x006959d0, nfs::car::AcquireTallSlot_6959d0);
NFS_BIND_CODE(0x00695a10, nfs::car::AcquireArenaSlot_695a10);
NFS_DIAGNOSTIC_CODE(0x00695a10, nfs::car::AcquireArenaSlot_695a10);
NFS_BIND_CODE(0x00697020, nfs::car::RigidBody_AttachedToWorld);
NFS_DIAGNOSTIC_CODE(0x00697020, nfs::car::RigidBody_AttachedToWorld);
NFS_BIND_CODE(0x00699f30, nfs::car::RigidBody_CanCollideWithObjects);
NFS_DIAGNOSTIC_CODE(0x00699f30, nfs::car::RigidBody_CanCollideWithObjects);
NFS_BIND_CODE(0x0069ab60, nfs::car::MayMeet_69ab60);
NFS_DIAGNOSTIC_CODE(0x0069ab60, nfs::car::MayMeet_69ab60);
NFS_BIND_CODE(0x006a64b0, nfs::car::HoldArenaSlot_6a64b0);
NFS_DIAGNOSTIC_CODE(0x006a64b0, nfs::car::HoldArenaSlot_6a64b0);
NFS_BIND_CODE(0x006b6510, nfs::car::FillPointWithField_6b6510);
NFS_DIAGNOSTIC_CODE(0x006b6510, nfs::car::FillPointWithField_6b6510);

}  // namespace nfs::car
