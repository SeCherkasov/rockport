#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/hash.h"
#include "game/ai/vehicles/aivehiclehuman.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::attrib { void NFS_THISCALL AIVehicle_SetGoal(void*, const unsigned*); }
namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using ReleaseEvent = void(void*, unsigned);
unsigned RacerGoalHash() {
    // Native429218 uses the 5CC240 hash entry.
    return ::nfs::HashString_5cc240(reinterpret_cast<const char*>(NFS_AT(rdata_00891524)));
}
void ConstructPhysicsEvent(void* state, void* event, unsigned handle, unsigned on) {
    // Native42926E keeps the normalized flag below the scalar callback's frame.
    asm volatile(
        "xorl %%edx, %%edx\n\ttestb %%bl, %%bl\n\tsetne %%dl\n\t"
        "movl %%eax, %%ecx\n\tpushl %%edx\n\tmovl (%%eax), %%edx\n\t"
        "call *0x90(%%edx)\n\tpushl %%ecx\n\tfstps (%%esp)\n\t"
        "pushl %%esi\n\tmovl %%edi, %%ecx\n\tcall " NFS_ASM_CODE(6428640)
        : "+a"(state)
        : "D"(event), "S"(handle), "b"(on)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}
}
struct AIVehicleHuman::ControlEvent {
    AIVehicleHuman* human;
    void* block;
    unsigned char on;
    volatile bool allocated;
};
void AIVehicleHuman::ReleaseDriverAttachment() {
    void* const owned = driver::Cell<void* volatile>(this, 0xb8);
    if (owned != nullptr) {
        driver::TableOf<driver::OwnedDriverTable>(owned).destroy(owned, 1);
        driver::Cell<void* volatile>(this, 0xb8) = nullptr;
    }
}
void AIVehicleHuman::AssignRacerGoal() {
    base.base.base.base.field_c4 = Global<volatile unsigned>(NFS_AT(sharedNullGameKey));
    const unsigned goal = RacerGoalHash();
    attrib::AIVehicle_SetGoal(this, &goal);
}
void AIVehicleHuman::CancelControlEvent(void* payload) {
    auto& event = *static_cast<ControlEvent*>(payload);
    if (event.allocated) {
        event.allocated = false;
        CodeAt<ReleaseEvent>(0x00627420u)(event.block, 0x14);
    }
}
void AIVehicleHuman::ConstructControlEvent(void* payload) {
    auto& event = *static_cast<ControlEvent*>(payload);
    void* const vehicle = driver::VehicleAI(event.human);
    void* const state = driver::TableOf<driver::VehicleTable>(vehicle).state(vehicle);
    void* const owner = event.human->base.base.base.base.field_34;
    const unsigned handle = driver::Cell<unsigned>(owner, 8);
    ConstructPhysicsEvent(state, event.block, handle, event.on);
    event.allocated = false;
}
void AIVehicleHuman::SetAIControl(unsigned char on) {
    // Native4291D6 holds the incoming byte before any callback can change
    // the physical caller cell. Keep a separate observable local snapshot.
    const volatile unsigned char heldOn = on;
    if (field_7d4 == heldOn) return;
    ReleaseDriverAttachment();
    AssignRacerGoal();
    field_7d4 = heldOn;
    void* const block = memory::BumpAllocate(0x14);
    if (block == nullptr) return;
    ControlEvent event;
    event.human = this;
    event.block = block;
    event.on = heldOn;
    event.allocated = true;
    platform::RunWithRuntimeCleanup(ConstructControlEvent, CancelControlEvent, &event);
}
int AIVehicleHuman::IsPlayerSteering() {
    if (field_7d4 != 0 || IsDragSteering() != 0) return 0;
    return 1;
}
void NFS_THISCALL SetAiControl_4291c0(void* face, unsigned char on) {
    auto* const human = reinterpret_cast<AIVehicleHuman*>(static_cast<unsigned char*>(face) - 0x7cc);
    human->SetAIControl(on);
}
int NFS_THISCALL IsPlayerSteering_435240(void* face) {
    auto* const human = reinterpret_cast<AIVehicleHuman*>(static_cast<unsigned char*>(face) - 0x7cc);
    return human->IsPlayerSteering();
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x004291c0, nfs::ai::SetAiControl_4291c0);
NFS_DIAGNOSTIC_CODE(0x004291c0, nfs::ai::SetAiControl_4291c0);
NFS_BIND_CODE(0x00435240, nfs::ai::IsPlayerSteering_435240);
NFS_DIAGNOSTIC_CODE(0x00435240, nfs::ai::IsPlayerSteering_435240);
