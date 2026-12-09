#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/math/scalar/turn_units.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/vehicles/driver_control.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "core/hook.h"
namespace nfs::world { void* NFS_THISCALL WRoadNav_GetOccludedPosition(void*); }
namespace nfs::ai {
void NFS_THISCALL UpdateReverseOverride_408730(void*, unsigned);
void NFS_THISCALL AIVehicle_OnGasBrake(void*, unsigned);
namespace {
using Occlusion = void NFS_THISCALL(void*, unsigned);
using Position = void* NFS_THISCALL(void*);
const volatile driver::ControlsTable& Controls(void* receiver) { return driver::TableOf<driver::ControlsTable>(receiver); }
unsigned long long Tail(VehicleControlTail tail) {
    return static_cast<unsigned long long>(reinterpret_cast<unsigned>(tail.slot)) << 32 |
           reinterpret_cast<unsigned>(tail.receiver);
}
VehicleDriverState State(AIVehicle* self) {
    return {driver::Cell<volatile unsigned char>(self, 0xcc), driver::Cell<volatile unsigned>(self, 0x84),
        &driver::Cell<volatile float>(self, 0x88), driver::Cell<volatile unsigned>(self, 0x94),
        self->field_a7, self->field_a8};
}
VehicleDriverSource Source(AIVehicle* self) {
    return {self,
        [](void* p) { return driver::Cell<void* volatile>(p, 0xe0); },
        [](void* p, unsigned word) { Controls(p).gas(p, word); },
        [](void* p, unsigned word) { Controls(p).brake(p, word); },
        [](void* p, unsigned word) { Controls(p).handbrake(p, word); },
        [](void* p, unsigned word) { Controls(p).auxiliary(p, word); },
        [](void* p, unsigned word) { Controls(p).steering(p, word); },
        [](void* p) { return Controls(p).pulse(p); },
        [](void* p) { return driver::Cell<volatile float>(p, 0x1c); },
        [](void* p) -> VehicleControlTail { return {p, &Controls(p).gas}; },
        [](void* p) -> VehicleControlTail { return {p, &Controls(p).brake}; },
        [](void* p) -> VehicleControlTail { return {p, &Controls(p).handbrake}; },
        [](void* p) { return driver::Cell<void* volatile>(p, 0xd4); },
        [](void* p) { return driver::TableOf<driver::GearTable>(p).reversing(p) != 0; },
        [](void* p) { return driver::TableOf<driver::GearTable>(p).kind(p); },
        [](void* p, unsigned mode) { driver::TableOf<driver::GearTable>(p).setKind(p, mode); },
        [](void* p) -> VehicleControlTail { return {p, &driver::TableOf<driver::GearTable>(p).setKind}; },
        [](void* p) { return driver::VehicleAI(p); },
        [](void* p) { return driver::TableOf<driver::ControlVehicleTable>(p).state(p); },
        [](void* p) { return driver::TableOf<driver::ControlStateTable>(p).kind(p); },
        [](void* p) -> unsigned char { return driver::TableOf<driver::ControlStateTable>(p).engaged(p); },
        [](void* p) -> math::Calculation { return driver::TableOf<driver::ControlStateTable>(p).speed(p); },
        [](void* p) { return driver::TableOf<driver::ControlVehicleTable>(p).player(p) != 0; },
        [](void* p) { return driver::Cell<void* volatile>(p, 0xd0); },
        [](void* p) { return driver::TableOf<driver::ControlTargetTable>(p).position(p); },
        [](void* p) { return driver::TableOf<driver::ControlTargetTable>(p).matrix(p); },
        [](void* p) { void* owner = driver::TableOf<driver::ControlVehicleTable>(p).owner(p); return driver::TableOf<driver::ControlOwnerTable>(owner).body(owner); },
        [](void* p) -> math::Calculation { return driver::TableOf<driver::ControlBodyTable>(p).speed(p); },
        [](void* p) { return driver::TableOf<driver::ControlVehicleTable>(p).navigation(p); },
        [](void* p) { CodeAt<Occlusion>(0x00776600u)(p, 1); },
        [](void* p) -> const void* { return const_cast<const driver::ControlVehicleTable*>(&driver::TableOf<driver::ControlVehicleTable>(p)); },
        [](void* p) -> const float* { return static_cast<const float*>(Named<Position>(&world::WRoadNav_GetOccludedPosition)(p)); },
        [](void* p, const void* held, const float* point) { static_cast<const volatile driver::ControlVehicleTable*>(held)->setPoint(p, point); },
        [](void* p) { return driver::Cell<void* volatile>(p, 0xd8); },
        [](void* p) -> math::Calculation { return driver::TableOf<driver::ControlRateTable>(p).period(p); }
    };
}
VehicleDriverTuning Tuning() {
    return {*reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatNegative0p707)), *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloatNegative0p2)), math::turnUnits.radiansPerTurn};
}
}
unsigned long long AIVehicle::SelectReverseExpiry(const volatile unsigned& elapsed) {
    return Tail(SelectVehicleReverseExpiry(elapsed, State(this), Source(this)));
}
unsigned long long AIVehicle::SelectPedalOutput() {
    return Tail(SelectVehiclePedalOutput(State(this), Source(this)));
}
void AIVehicle::UpdateReverseSelection() { UpdateVehicleReverseSelection(State(this), Source(this), Tuning()); }
void NFS_THISCALL AIVehicle::UpdateSteering(unsigned) { UpdateVehicleSteering(State(this), Source(this), Tuning()); }
struct DriverControlsEntry {
    __attribute__((noipa)) static unsigned long long Reverse(AIVehicle* self, volatile unsigned& elapsed) {
        const unsigned long long tail = self->SelectReverseExpiry(elapsed);
        if (static_cast<unsigned>(tail) != 0) elapsed = 2;
        return tail;
    }
    __attribute__((noipa)) static unsigned long long Pedals(AIVehicle* self, volatile unsigned& incoming) {
        const unsigned long long tail = self->SelectPedalOutput();
        if (static_cast<unsigned>(tail) != 0) incoming = 0x3f800000;
        return tail;
    }
};
// Native terminal callbacks reuse the original incoming word and return address.
// EDX:EAX transports the held-vptr slot address and receiver. The callback slot
// is read after publishing the actual incoming word, as in the native tail.
#define CONTROL_TAIL_ENTRY(helper) \
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\tcall %P0\n\t" \
        "leal 8(%%esp), %%esp\n\ttestl %%eax, %%eax\n\tjz 1f\n\tmovl %%eax, %%ecx\n\tjmp *(%%edx)\n1:\n\tret $4" \
        : : "i"(&DriverControlsEntry::helper))
__attribute__((naked)) void NFS_THISCALL UpdateReverseOverride_408730(void*, unsigned) { CONTROL_TAIL_ENTRY(Reverse); }
__attribute__((naked)) void NFS_THISCALL AIVehicle_OnGasBrake(void*, unsigned) { CONTROL_TAIL_ENTRY(Pedals); }
#undef CONTROL_TAIL_ENTRY
__attribute__((naked)) void NFS_THISCALL AIVehicle::UpdateReverseOverride(unsigned) { asm volatile("jmp %P0" : : "i"(&UpdateReverseOverride_408730)); }
__attribute__((naked)) void NFS_THISCALL AIVehicle::UpdatePedals(unsigned) { asm volatile("jmp %P0" : : "i"(&AIVehicle_OnGasBrake)); }
void NFS_THISCALL OnReverse_415140(void* self, unsigned) { static_cast<AIVehicle*>(self)->UpdateReverseSelection(); }
void NFS_THISCALL OnSteering_415290(void* self, unsigned word) { static_cast<AIVehicle*>(self)->UpdateSteering(word); }
}  // namespace nfs::ai
NFS_BIND_CODE(0x00408730, nfs::ai::UpdateReverseOverride_408730);
NFS_DIAGNOSTIC_CODE(0x00408730, nfs::ai::UpdateReverseOverride_408730);
NFS_BIND_CODE(0x00408430, nfs::ai::AIVehicle_OnGasBrake);
NFS_DIAGNOSTIC_CODE(0x00408430, nfs::ai::AIVehicle_OnGasBrake);
NFS_BIND_CODE(0x00415140, nfs::ai::OnReverse_415140);
NFS_DIAGNOSTIC_CODE(0x00415140, nfs::ai::OnReverse_415140);
NFS_BIND_CODE(0x00415290, nfs::ai::OnSteering_415290);
NFS_DIAGNOSTIC_CODE(0x00415290, nfs::ai::OnSteering_415290);
