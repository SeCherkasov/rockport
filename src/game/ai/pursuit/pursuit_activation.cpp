#include "game/ai/pursuit/aivehiclepursuit.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/ai/pursuit/pursuit_activation_interfaces.h"
#include "game/ai/targets/target.h"
#include "core/hash.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void NFS_THISCALL AIVehicle_SetGoal(void*, const unsigned*);
}

namespace nfs::ai {
namespace {
void* VehicleAI(AIVehiclePursuit& owner) { return owner.base.base.pad_4c; }
using Word = unsigned __attribute__((may_alias));
}

void AIVehiclePursuit::EnablePursuitState() {
    void* const vehicle = VehicleAI(*this);
    void* const state = activation::Table<copcar::VehicleAITable>(vehicle)->state(vehicle);
    activation::Table<activation::StateTable>(state)->enable(state, 0x7000u);
}

void AIVehiclePursuit::BindPursuitTarget(const volatile unsigned* arguments) {
    // Native reads this formal only after the initial state callbacks.
    auto* const subject = reinterpret_cast<AITarget*>(arguments[0]);
    void* const vehicle = VehicleAI(*this);
    if (subject != nullptr) {
        auto* const target = static_cast<AITarget*>(
            activation::Table<copcar::VehicleAITable>(vehicle)->target(vehicle));
        if (subject == target || subject->active == 0) return;
        void* const trackedVehicle = subject->vehicle;
        if (trackedVehicle != nullptr) target->AcquireVehicle(trackedVehicle);
        else target->AcquirePoint(const_cast<const unsigned*>(subject->position.words));
    } else {
        // The second subject is held across the target query.
        void* const trackedVehicle = reinterpret_cast<void*>(arguments[1]);
        if (trackedVehicle == nullptr) return;
        auto* const target = static_cast<AITarget*>(
            activation::Table<copcar::VehicleAITable>(vehicle)->target(vehicle));
        target->AcquireVehicle(trackedVehicle);
    }
}

void AIVehiclePursuit::RefreshPursuitSegment() {
    auto& vehicle = static_cast<volatile AIVehicle&>(base.base);
    const auto* const target = static_cast<const AITarget*>(vehicle.field_a0);
    if (target->active == 0) return;
    void* const body = vehicle.field_d0;
    const float* const position = activation::Table<activation::PositionTable>(body)->position(body);
    // The position callback can replace the target. Native reloads +0xa0.
    const auto* const current = static_cast<const AITarget*>(vehicle.field_a0);
    const bool inside = AIVehicle::ProbeWorldSegment(position, current->position.components);
    vehicle.field_a6 = inside ? 0 : 1;
}

void AIVehiclePursuit::SelectPursuitGoal(volatile unsigned& subjectOrGoal) {
    void* const pursuit = &field_758;
    activation::Table<activation::PursuitTable>(pursuit)->enable(pursuit, 1);
    void* const vehicle = VehicleAI(*this);
    void* const state = activation::Table<copcar::VehicleAITable>(vehicle)->state(vehicle);
    const auto* const name = static_cast<const activation::NamedState*>(
        activation::Table<activation::StateTable>(state)->activeName(state));
    unsigned key = name->key;
    // Keep the native key read before the fresh global selector read.
    asm volatile("" : "+r"(key) : : "memory");
    const unsigned known = static_cast<const volatile unsigned&>(::nfs::car::HelicopterVehicleKind());
    const char* const goal = key == known
        ? reinterpret_cast<const char*>(NFS_AT(rdata_00891160))
        : reinterpret_cast<const char*>(NFS_AT(rdata_0089092C));
    // The accepted hash API implements the same name hash. Its result replaces
    // the original first formal, whose address is passed through SetGoal.
    subjectOrGoal = HashString(goal);
    attrib::AIVehicle_SetGoal(&base.base, const_cast<const unsigned*>(&subjectOrGoal));
}

void AIVehiclePursuit::StartPursuitArguments(volatile unsigned* arguments) {
    EnablePursuitState();
    BindPursuitTarget(arguments);
    RefreshPursuitSegment();
    SelectPursuitGoal(arguments[0]);
}

void AIVehiclePursuit::StartPursuit(AITarget* subject, void* vehicle) {
    volatile unsigned arguments[2] = {
        reinterpret_cast<unsigned>(subject), reinterpret_cast<unsigned>(vehicle)};
    StartPursuitArguments(arguments);
}

struct PursuitActivationEntry {
    __attribute__((noipa)) static void Run(AIVehiclePursuit* owner,
                                          volatile unsigned* arguments) {
        owner->StartPursuitArguments(arguments);
    }
};

// Native42AB80 enters IPursuitAI +0x758. Borrow both original stack words:
// the first is read late and later overwritten with the selected goal hash.
__attribute__((naked, noipa)) void NFS_THISCALL StartPursuit_42ab80(void*, void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $0x758,%%ecx\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[run]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [run] "i"(&PursuitActivationEntry::Run) : "memory");
}
} // namespace nfs::ai

NFS_BIND_CODE(0x0042ab80, nfs::ai::StartPursuit_42ab80);
NFS_DIAGNOSTIC_CODE(0x0042ab80, nfs::ai::StartPursuit_42ab80);
