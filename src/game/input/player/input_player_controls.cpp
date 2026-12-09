#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/sim/registered_interface.h"
#include "game/input/player/input_player.h"
#include "game/sim/interface_registry.h"
#include "game/math/vectors/vector_constant_operands.h"

#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::input {
namespace {

using Plain = void NFS_THISCALL(void*);
using Test = unsigned char NFS_THISCALL(void*);
using Get = void* NFS_THISCALL(void*);
using Integer = int NFS_THISCALL(void*);
using Real = long double NFS_THISCALL(void*);
using SetWord = void NFS_THISCALL(void*, unsigned);
using SetInteger = unsigned char NFS_THISCALL(void*, int);
using Send = void NFS_THISCALL(void*, void*);
using Ramp = long double(unsigned, unsigned, unsigned);
using RawWord __attribute__((may_alias)) = unsigned;

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T Read(void* object, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        reinterpret_cast<unsigned>(object) + offset);
}

template <class Fn>
Fn* TableSlot(void* table, unsigned offset) {
    return Read<Fn*>(table, offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return TableSlot<Fn>(Read<void*>(object, 0u), offset);
}

unsigned ArgumentWord(const unsigned& word) {
    return *reinterpret_cast<const volatile RawWord*>(&word);
}

// Preserve the FST32 spill while retaining the unrounded ST0 value.
long double StoreSpeed(long double speed, volatile float& rounded) {
    long double carried;
    __asm__ volatile("fsts %1" : "=t"(carried), "=m"(rounded) : "0"(speed));
    return carried;
}

// Negate the carried x87 value before its first reverse FST32 rounding.
unsigned ReverseSpeedWord(long double speed) {
    unsigned word;
    __asm__ volatile("fchs\n\tfstps %0"
                     : "=m"(word) : "t"(speed) : "st");
    return word;
}

}  // namespace

void InputPlayer::ResetControls() {
    input.controls.Clear();
    auto* const fields = static_cast<volatile InputPlayer*>(this);
    fields->gas = 0.0f;
    fields->brake = 0.0f;
    fields->unk_324 = 0.0f;
    fields->unk_328 = 0.0f;
    fields->unk_310 = 0u;
    fields->steeringNegative = 0.0f;
    fields->steeringPositive = 0.0f;
    actions.Reset();
}

void InputPlayer::SetBlocked(unsigned char wanted) {
    auto* const fields = static_cast<volatile InputPlayer*>(this);
    if (fields->blocked == wanted) {
        return;
    }
    fields->blocked = wanted;
    actions.SetEnabled(wanted == 0u ? 1u : 0u);
}

unsigned char InputPlayer::IsBlocked() const {
    return static_cast<const volatile InputPlayer*>(this)->blocked;
}

unsigned InputPlayer::HasAuxiliaryControl() const {
    return static_cast<const volatile InputPlayer*>(this)->unk_324 >
        NFS_OBJ(sharedFloatZero) ? 1u : 0u;
}

unsigned InputPlayer::HasSecondaryControl() const {
    return static_cast<const volatile InputPlayer*>(this)->unk_328 >
        NFS_OBJ(sharedFloatZero) ? 1u : 0u;
}

bool InputPlayer::IsAutomaticShift() {
    auto* const fields = static_cast<volatile InputPlayer*>(this);
    void* const first = fields->secondaryInterface;
    if (first != nullptr && Slot<Test>(first, 0xcu)(first) != 0u) {
        return true;
    }
    void* const owner = fields->owner;
    void* const object = Slot<Get>(owner, 0x20u)(owner);
    if (object != nullptr && Slot<Get>(object, 0x14u)(object) != nullptr) {
        void* const record = Slot<Get>(object, 0x14u)(object);
        if (Read<unsigned char>(record, 0x11u) == 1u) {
            return false;
        }
    }
    void* const mode = fields->vehicleInterface;
    return Slot<Integer>(mode, 0x30u)(mode) != 1;
}

void InputPlayer::Simulate() {
    auto* const fields = static_cast<volatile InputPlayer*>(this);
    void* input = fields->vehicleInterface;
    if (Slot<Test>(input, 0x74u)(input) == 0u) {
        return;
    }
    void* const controls = Controls();
    Slot<Plain>(controls, 4u)(controls);
    Slot<SetWord>(controls, 0x1cu)(controls, 0x3f800000u);
    input = fields->vehicleInterface;
    if ((Slot<Test>(input, 0x74u)(input) & 2u) == 0u) {
        return;
    }
    void* const what = reinterpret_cast<void*>(math::ZeroVectorAddressWord());
    void* owner = fields->owner;
    void* target = Slot<Get>(owner, 0x54u)(owner);
    Slot<Send>(target, 0x64u)(target, what);
    owner = fields->owner;
    target = Slot<Get>(owner, 0x54u)(owner);
    Slot<Send>(target, 0x60u)(target, what);
}

bool InputPlayer::ShiftBy(int direction) {
    if (direction == 0) {
        return false;
    }
    auto* const fields = static_cast<volatile InputPlayer*>(this);
    void* const holder = fields->vehicleInterface;
    if (holder == nullptr) {
        return false;
    }
    void* const gearbox = static_cast<sim::InterfaceRegistry*>(
        Read<void*>(holder, 4u))->Find(CodeAddress(0x00404010u));
    if (gearbox == nullptr) {
        return false;
    }
    const int limit = Slot<Integer>(gearbox, 8u)(gearbox);
    const int place = Slot<Integer>(gearbox, 4u)(gearbox);
    const int wanted = std::bit_cast<int>(
        static_cast<unsigned>(place) + static_cast<unsigned>(direction));
    const int chosen = wanted < 1 ? 1 : wanted > limit ? limit : wanted;
    if (place == 0 || chosen == place) {
        return false;
    }
    void* const again = fields->vehicleInterface;
    if (Slot<Test>(again, 0x20u)(again) != 0u && chosen > 2) {
        return false;
    }
    void* const controls = Controls();
    if (Slot<Test>(controls, 0x40u)(controls) == 0u) {
        return Slot<SetInteger>(gearbox, 0xcu)(gearbox, chosen) != 0u;
    }
    void* found = nullptr;
    if (static_cast<::nfs::sim::RegisteredInterface*>(gearbox)->FindAndPublishKey(
        ::nfs::CodeAddress(0x0068a8a0u), &found) == 0u) {
        return false;
    }
    return Slot<SetInteger>(found, 4u)(found, chosen) != 0u;
}

void InputPlayer::ApplyBrakeAssist(const unsigned& throttleWord,
                                 const unsigned& brakeWord) {
    auto* const fields = static_cast<volatile InputPlayer*>(this);
    void* const gearbox = static_cast<sim::InterfaceRegistry*>(
        Read<void*>(fields->vehicleInterface, 4u))->Find(CodeAddress(0x00404010u));
    if (gearbox == nullptr) {
        return;
    }
    if (std::bit_cast<float>(ArgumentWord(throttleWord)) >
            NFS_OBJ(sharedFloatZero) ||
        std::bit_cast<float>(ArgumentWord(brakeWord)) >
            NFS_OBJ(sharedFloatZero)) {
        return;
    }
    const int gear = Slot<Integer>(gearbox, 4u)(gearbox);
    void* const car = fields->vehicleInterface;
    volatile float roundedSpeed;
    const long double speed = StoreSpeed(
        Slot<Real>(car, 0x90u)(car), roundedSpeed);
    unsigned speedWord;
    unsigned maximumWord;
    if (gear >= 1) {
        if (!(speed < NFS_OBJ(sharedFloat8))) {
            return;
        }
        speedWord = std::bit_cast<unsigned>(static_cast<float>(roundedSpeed));
        maximumWord = 0x41000000u;
    } else {
        speedWord = ReverseSpeedWord(speed);
        maximumWord = 0x41200000u;
    }
    void* const table = Read<void*>(Controls(), 0u);
    const long double ramp = CodeAt<Ramp>(0x00401ae0u)(
        speedWord, 0u, maximumWord);
    volatile float amount = static_cast<long double>(
        NFS_OBJ(sharedUnitAndBaseInterface, .unity)) - ramp * NFS_OBJ(sharedFloatThreeQuarters);
    TableSlot<SetWord>(table, 0x1cu)(
        Controls(), std::bit_cast<unsigned>(static_cast<float>(amount)));
}

void InputPlayer::ApplyDirectionAssist(const unsigned& throttleWord,
                                     const unsigned& brakeWord) {
    auto* const fields = static_cast<volatile InputPlayer*>(this);
    void* const car = fields->vehicleInterface;
    if (car == nullptr) {
        return;
    }
    void* const gearbox = static_cast<sim::InterfaceRegistry*>(
        Read<void*>(car, 4u))->Find(CodeAddress(0x00404010u));
    if (gearbox == nullptr) {
        return;
    }
    void* const again = fields->vehicleInterface;
    volatile float roundedSpeed = Slot<Real>(again, 0x90u)(again);
    const int gear = Slot<Integer>(gearbox, 4u)(gearbox);
    const float speed = roundedSpeed;
    if (gear != 0) {
        if (speed < NFS_OBJ(rdata_008AACEC, .field_00) &&
            std::bit_cast<float>(ArgumentWord(brakeWord)) >
                NFS_OBJ(sharedFloatZero) &&
            std::bit_cast<float>(ArgumentWord(throttleWord)) ==
                NFS_OBJ(sharedFloatZero)) {
            Slot<SetInteger>(gearbox, 0xcu)(gearbox, 0);
        }
    } else if (speed > NFS_OBJ(rdata_008AAC64, .field_00) &&
               (std::bit_cast<float>(ArgumentWord(brakeWord)) ==
                    NFS_OBJ(sharedFloatZero) ||
                std::bit_cast<float>(ArgumentWord(throttleWord)) >
                    NFS_OBJ(sharedFloatZero))) {
        Slot<SetInteger>(gearbox, 0xcu)(gearbox, 2);
    }
    if (Slot<Integer>(gearbox, 4u)(gearbox) != 0) {
        return;
    }
    const unsigned brake = ArgumentWord(brakeWord);
    Slot<SetWord>(Controls(), 0x18u)(Controls(), brake);
    const unsigned throttle = ArgumentWord(throttleWord);
    Slot<SetWord>(Controls(), 0x1cu)(Controls(), throttle);
}

}  // namespace nfs::input
