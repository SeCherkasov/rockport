#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/sim/cinematic_storage.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/vehicles/pvehicle.h"
#include "core/original_data/shared/objects.h"

// Per-step body and effects publication.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

namespace {

// Slot 0x54 of the member at +0x2C -- thiscall, nothing (answer unused);
// slot 0x24 answers a byte.
using Touch6703b0Fn = void* NFS_THISCALL(void* self);
using Flag6703b0Fn = unsigned char NFS_THISCALL(void* self);
// Slots 0xA0 (set) and 0xA4 (clear) of the effects member at +0xAC --
// thiscall, one word: the bits.
using Bits6703b0Fn = void NFS_THISCALL(void* self, unsigned bits);
// Slot 0x8 of the member at +0xE8 -- thiscall, nothing: a record with a
// float at +0x18.
using Record6703b0Fn = const unsigned char* NFS_THISCALL(void* self);

}  // namespace

// 0x006703B0, 255 bytes. PVehicle::OnTaskFX: touch the body, set effect 7
// unless 0x9885C8 is set, then drive effect 0x38 from the record at
// [+0xE8] (positive +0x18): while the member's flag is clear the time at
// +0x150 accumulates (or resets) and the effect is on only past 0.5;
// with the flag set it follows the record directly. Effect 0xC0 follows
// slot 0x14 of +0xFC. thiscall, `ret 0x4`.
void NFS_THISCALL PVehicle::UpdateEffects(void* self, float step) {
    auto* const vehicle = static_cast<PVehicle*>(self);
    void* const member = static_cast<unsigned char*>(self) + 0x2C;
    Slot<Touch6703b0Fn>(member, 0x54)(member);
    void* const effects = static_cast<unsigned char*>(self) + 0xAC;
    if (Global<int>(::nfs::sim::CinematicDirectorAddress()) == 0) {
        Slot<Bits6703b0Fn>(effects, 0xA0)(effects, 7u);
    }
    bool active = false;
    void* const source = vehicle->field_e8;
    if (source != nullptr) {
        const unsigned char* const record =
            Slot<Record6703b0Fn>(source, 0x8)(source);
        if (*reinterpret_cast<const float*>(record + 0x18) >
            NFS_OBJ(sharedFloatZero)) {
            active = true;
        }
    }
    bool on;
    if (Slot<Flag6703b0Fn>(member, 0x24)(member) == 0) {
        // Stored and read back: the test sees the rounded time.
        volatile float& timer = At<volatile float>(self, 0x150);
        if (active) {
            timer = static_cast<float>(static_cast<long double>(step) +
                                       timer);
        } else {
            timer = 0.0f;
        }
        on = timer > NFS_OBJ(sharedGeneralHalf);
    } else {
        on = active;
    }
    if (on) {
        Slot<Bits6703b0Fn>(effects, 0xA0)(effects, 0x38u);
    } else {
        Slot<Bits6703b0Fn>(effects, 0xA4)(effects, 0x38u);
    }
    void* const siren = vehicle->field_fc;
    if (siren != nullptr && Slot<Flag6703b0Fn>(siren, 0x14)(siren) != 0) {
        Slot<Bits6703b0Fn>(effects, 0xA0)(effects, 0xC0u);
        return;
    }
    Slot<Bits6703b0Fn>(effects, 0xA4)(effects, 0xC0u);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006703b0, nfs::car::PVehicle::UpdateEffects);
NFS_DIAGNOSTIC_CODE(0x006703b0, nfs::car::PVehicle::UpdateEffects);
