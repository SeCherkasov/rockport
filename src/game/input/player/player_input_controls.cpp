#include "game/input/player/player_input.h"
#include "core/original.h"
#include "game/sim/interface_registry.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace {
using FloatWord __attribute__((may_alias)) = float;
using RawWord __attribute__((may_alias)) = unsigned;

long double ReadFloat(const unsigned& word) {
    return *reinterpret_cast<const volatile FloatWord*>(&word);
}
}  // namespace

void PlayerControls::Register(void* registry) {
    auto* const fields = static_cast<volatile PlayerControls*>(this);
    fields->table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    fields->list = registry;
    static_cast<sim::InterfaceRegistry*>(registry)->Insert(CodeAddress(0x00403f90u), this);
    fields->table = NFS_AT(rdata_008AAE98);
}

void PlayerControls::Unregister(void* registry) {
    auto* const fields = static_cast<volatile PlayerControls*>(this);
    fields->table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    static_cast<sim::InterfaceRegistry*>(registry)->Remove(this);
}

void PlayerControls::InitializeValues() {
    auto& fields = static_cast<volatile PlayerControls*>(this)->values;
    fields.banking = 0u;
    fields.steering = 0u;
    fields.steeringVertical = 0u;
    fields.strafeVertical = 0u;
    fields.strafeHorizontal = 0u;
    fields.gas = 0u;
    fields.brake = 0u;
    fields.handBrake = 0u;
    fields.unk_20 = 0u;
    fields.nos = 0u;
}

void PlayerControls::Clear() {
    // Retain the port's nine-word reset, including the final padding bytes.
    const unsigned first = reinterpret_cast<unsigned>(&values);
    for (unsigned index = 0; index != 9u; ++index) {
        *reinterpret_cast<volatile RawWord*>(first + index * 4u) = 0u;
    }
}

void PlayerControls::SetSteering(unsigned word) {
    static_cast<volatile PlayerControls*>(this)->values.steering = word;
}
void PlayerControls::SetGas(unsigned word) {
    static_cast<volatile PlayerControls*>(this)->values.gas = word;
}
void PlayerControls::SetBrake(unsigned word) {
    static_cast<volatile PlayerControls*>(this)->values.brake = word;
}
PlayerControlValues* PlayerControls::Values() {
    return &values;
}
void PlayerControls::SetHandBrake(unsigned word) {
    static_cast<volatile PlayerControls*>(this)->values.handBrake = word;
}
bool PlayerControls::HasHandBrake() const {
    return ReadFloat(values.handBrake) != 0.0L;
}
void NFS_THISCALL PlayerControls::SetFlag(PlayerControls*, unsigned char) {
    // This slot returns no value but only replaces AL, retaining upper EAX.
    asm volatile(
        "movb 4(%%esp),%%al\n\ttestb %%al,%%al\n\tsetne %%al\n\t"
        "movb %%al,%c0(%%ecx)\n\tret $4"
        : : "i"(offsetof(PlayerControls, values) + offsetof(PlayerControlValues, unk_20))
        : "eax", "cc", "memory");
}
unsigned char PlayerControls::FlagIsSet() const {
    return static_cast<const volatile PlayerControls*>(this)->values.unk_20 != 0u;
}
void PlayerControls::SetSteeringVertical(unsigned word) {
    static_cast<volatile PlayerControls*>(this)->values.steeringVertical = word;
}
void PlayerControls::SetBanking(unsigned word) {
    static_cast<volatile PlayerControls*>(this)->values.banking = word;
}
long double PlayerControls::Banking() const {
    return ReadFloat(values.banking);
}
void PlayerControls::SetNOS(unsigned char on) {
    static_cast<volatile PlayerControls*>(this)->values.nos = on;
}
void PlayerInput::SetStrafeVertical(unsigned word) {
    static_cast<volatile PlayerInput*>(this)->controls.values.strafeVertical = word;
}
void PlayerInput::SetStrafeHorizontal(unsigned word) {
    static_cast<volatile PlayerInput*>(this)->controls.values.strafeHorizontal = word;
}

}  // namespace nfs::input
