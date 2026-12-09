#include "core/original_data/shared/shared_float_operands.h"
#include "game/ai/vehicles/aivehiclepid.h"
#include "game/ai/vehicles/pedal_control.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "game/ai/original_data/objects.h"
#include "core/hook.h"
namespace nfs::ai {
void NFS_THISCALL AIVehiclePid_OnGasBrake(void*, unsigned);
namespace {
const volatile driver::ControlsTable& Controls(void* receiver) { return driver::TableOf<driver::ControlsTable>(receiver); }
struct PedalContext { AIVehiclePid* self; void* vehicle; };
}
void AIVehiclePid::UpdatePedalsArgument(volatile unsigned& step) {
    PedalContext context{this, driver::VehicleAI(this)};
    const PidPedalState state{driver::Cell<volatile unsigned>(this, 0x84), base.field_a7,
        base.field_a8, pedalDemandWord, previousTargetWord};
    const PidPedalSource source{&context,
        [](void* p) -> unsigned { auto* c = static_cast<PedalContext*>(p); return driver::TableOf<driver::ControlVehicleTable>(c->vehicle).channels(c->vehicle); },
        [](void* p) { return driver::Cell<void* volatile>(static_cast<PedalContext*>(p)->self, 0xe0); },
        [](void* p, unsigned word) { Controls(p).gas(p, word); },
        [](void* p, unsigned word) { Controls(p).brake(p, word); },
        [](void* p, unsigned word) { Controls(p).handbrake(p, word); },
        [](void* p, unsigned word) { Controls(p).auxiliary(p, word); },
        [](void* p) { auto* c = static_cast<PedalContext*>(p); void* state = driver::TableOf<driver::ControlVehicleTable>(c->vehicle).state(c->vehicle); return driver::TableOf<driver::ControlStateTable>(state).airborne(state) != 0; },
        [](void* p) { void* gear = driver::Cell<void* volatile>(static_cast<PedalContext*>(p)->self, 0xd4); return gear != nullptr && driver::TableOf<driver::GearTable>(gear).reversing(gear) != 0; },
        [](void* p) -> math::Calculation { auto* c = static_cast<PedalContext*>(p); void* state = driver::TableOf<driver::ControlVehicleTable>(c->vehicle).state(c->vehicle); return driver::TableOf<driver::ControlStateTable>(state).speed(state); },
        [](void* p) { return static_cast<PedalContext*>(p)->self->pedalError; },
        [](void* p) -> VehicleControlTail { return {p, &Controls(p).brake}; }
    };
    const PidPedalTuning tuning{*reinterpret_cast<const volatile float*>(NFS_AT(rdata_00890810)),
        *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatNegative0p1)), *reinterpret_cast<const volatile float*>(NFS_AT(rdata_00890808))};
    UpdatePidPedals(step, state, source, tuning);
}
struct PidPedalsEntry {
    __attribute__((noipa)) static void Run(AIVehiclePid* self, volatile unsigned& step) { self->UpdatePedalsArgument(step); }
};
__attribute__((naked)) void NFS_THISCALL AIVehiclePid_OnGasBrake(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\tcall %P0\n\tleal 8(%%esp), %%esp\n\tret $4"
        : : "i"(&PidPedalsEntry::Run));
}
__attribute__((naked)) void NFS_THISCALL AIVehiclePid::UpdatePedals(unsigned) { asm volatile("jmp %P0" : : "i"(&AIVehiclePid_OnGasBrake)); }
} // namespace nfs::ai
NFS_BIND_CODE(0x0042a0b0, nfs::ai::AIVehiclePid_OnGasBrake);
NFS_DIAGNOSTIC_CODE(0x0042a0b0, nfs::ai::AIVehiclePid_OnGasBrake);
