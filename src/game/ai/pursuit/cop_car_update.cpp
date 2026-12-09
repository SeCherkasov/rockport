#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/object_index_storage.h"
#include "game/ai/pursuit/aivehiclecopcar.h"
#include "game/ai/pursuit/cop_car_interfaces.h"
#include "game/ai/targets/target.h"
#include "game/ai/vehicles/aivehicleworldcollision.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/manager_publication.h"

namespace nfs::ai {
void NFS_THISCALL Update_431ef0(void*, unsigned);
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void* VehicleAI(AIVehicleCopCar* self) { return reinterpret_cast<unsigned char*>(self) + 0x4c; }
void* PursuitAI(AIVehicleCopCar* self) { return &self->base.field_758; }
void** PrimaryFirst() {
    return Global<void** volatile>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(1u)));
}
int PrimaryCount() {
    return Global<volatile int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(1u)));
}
void** SecondaryFirst() {
    return Global<void** volatile>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(6u)));
}
int SecondaryCount() {
    return Global<volatile int>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(6u)));
}
}
bool AIVehicleCopCar::WatchPrimaryVehicles() {
    const int initialCount = PrimaryCount();
    void** cursor = PrimaryFirst();
    void** end = cursor + initialCount;
    while (cursor != end) {
        if (ConsiderPursuit(*static_cast<void* const volatile*>(cursor)) != 0) return true;
        // Initial count→array; each callback backedge reads array→count.
        void** const first = PrimaryFirst();
        const int count = PrimaryCount();
        ++cursor;
        end = first + count;
    }
    return false;
}
void AIVehicleCopCar::WatchSecondaryVehicles() {
    const int initialCount = SecondaryCount();
    void** cursor = SecondaryFirst();
    void** end = cursor + initialCount;
    while (cursor != end) {
        void* const vehicle = *static_cast<void* const volatile*>(cursor);
        const int kind = copcar::TableOf<copcar::VehicleTable>(vehicle).kind(vehicle);
        if (kind != 0 && kind != 6 && ConsiderPursuit(vehicle) != 0) return;
        void** const first = SecondaryFirst();
        const int count = SecondaryCount();
        ++cursor;
        end = first + count;
    }
}
void AIVehicleCopCar::WatchForPerpetrators() {
    void* const pursuit = PursuitAI(this);
    if (copcar::TableOf<copcar::PursuitTable>(pursuit).active(pursuit) != 0) return;
    if (WatchPrimaryVehicles()) return;
    void* const world = NFS_OBJ(copManagerPursuitFace);
    if (world == nullptr || copcar::TableOf<copcar::WorldTable>(world).running(world) == 0) return;
    WatchSecondaryVehicles();
}
void AIVehicleCopCar::PlaceOnGround() {
    void* const vehicle = VehicleAI(this);
    void* owner = copcar::TableOf<copcar::VehicleAITable>(vehicle).owner(vehicle);
    void* body = copcar::TableOf<copcar::OwnerTable>(owner).body(owner);
    float forward[3], position[3];
    copcar::TableOf<copcar::BodyTable>(body).forward(body, forward);
    owner = copcar::TableOf<copcar::VehicleAITable>(vehicle).owner(vehicle);
    body = copcar::TableOf<copcar::OwnerTable>(owner).body(owner);
    const float* const source = copcar::TableOf<copcar::BodyTable>(body).position(body);
    // Native431F80 loads Y before reading Z, and rounds Y only once.
    asm volatile("movl 0(%[source]), %%eax\n\t"
                 "movl %%eax, 0(%[position])\n\t"
                 "movl 4(%[source]), %%eax\n\t"
                 "movl %%eax, 4(%[position])\n\t"
                 "flds 4(%[position])\n\t"
                 "movl 8(%[source]), %%eax\n\t"
                 "fadds %[lift]\n\t"
                 "fstps 4(%[position])\n\t"
                 "movl %%eax, 8(%[position])"
                 : "=m"(position)
                 : [source] "r"(source), [position] "r"(position),
                   [lift] "m"(NFS_OBJ(earlySharedFloat1p5))
                 : "eax", "st", "memory");
    void* state = copcar::TableOf<copcar::VehicleAITable>(vehicle).state(vehicle);
    if (copcar::TableOf<copcar::StateTable>(state).place(state, position, forward) == 0) {
        state = copcar::TableOf<copcar::VehicleAITable>(vehicle).state(vehicle);
        copcar::TableOf<copcar::StateTable>(state).place(state, position, forward);
    }
    copcar::TableOf<copcar::VehicleAITable>(vehicle).enterGround(vehicle);
}
void AIVehicleCopCar::UpdateGrounding() {
    void* const vehicle = VehicleAI(this);
    void* const owner = copcar::TableOf<copcar::VehicleAITable>(vehicle).state(vehicle);
    const bool kindTwo = copcar::TableOf<copcar::StateTable>(owner).kind(owner) == 2;
    void* const state = copcar::TableOf<copcar::VehicleAITable>(vehicle).state(vehicle);
    if (copcar::TableOf<copcar::StateTable>(state).grounded(state) != 0) {
        if (!kindTwo) copcar::TableOf<copcar::VehicleAITable>(vehicle).leaveGround(vehicle);
    } else if (kindTwo) {
        PlaceOnGround();
    }
}
void AIVehicleCopCar::UpdateCollisionProbe() {
    AIVehicle& vehicle = base.base.base;
    auto* const target = *reinterpret_cast<AITarget* const volatile*>(&vehicle.field_a0);
    if (target->active == 0) return;
    void* const body = *reinterpret_cast<void* const volatile*>(&vehicle.field_d0);
    const float* const from = copcar::TableOf<copcar::CollisionBodyTable>(body).position(body);
    auto* const freshTarget = *reinterpret_cast<AITarget* const volatile*>(&vehicle.field_a0);
    const bool hit = AIVehicle::ProbeWorldSegment(from,
        freshTarget->position.components);
    vehicle.field_a6 = hit == 0 ? 1 : 0;
}
void AIVehicleCopCar::StepAttachments(unsigned elapsedWord) {
    base.base.base.UpdateRoadNavigation();
    void* const helper = *reinterpret_cast<void* const volatile*>(
        reinterpret_cast<unsigned char*>(this) + 0xb8);
    if (helper != nullptr) copcar::TableOf<copcar::AttachedTable>(helper).update(helper, elapsedWord);
}
void AIVehicleCopCar::UpdateArgument(const volatile unsigned& elapsedWord) {
    UpdateGrounding();
    // Native431FD3 captures the word only after all grounding callbacks.
    const unsigned snapshot = elapsedWord;
    AIVehiclePursuit::Update(&base, snapshot);
    auto& timer = *reinterpret_cast<float*>(reinterpret_cast<unsigned char*>(this) + 0xb0);
    asm volatile("flds %[elapsed]\n\tfadds %[timer]\n\tfstps %[timer]"
                 : [timer] "+m"(timer) : [elapsed] "m"(elapsedWord) : "st", "memory");
    // Native431FE9 pushes the held DWORD; this view avoids float materialization.
    base.base.base.UpdateReverseOverride(snapshot);
    UpdateCollisionProbe();
    StepAttachments(snapshot);
    WatchForPerpetrators();
}
__attribute__((naked)) void NFS_THISCALL AIVehicleCopCar::Update(unsigned) {
    asm volatile("jmp %P0" : : "i"(&Update_431ef0));
}
// Kept separate from perception entry helpers to avoid cross-TU private views.
struct CopCarUpdateEntry {
    __attribute__((noipa)) static void Run(AIVehicleCopCar* self,
                                          const volatile unsigned& elapsedWord) {
        self->UpdateArgument(elapsedWord);
    }
};
void NFS_THISCALL WatchForPerps_42f570(void* self) {
    static_cast<AIVehicleCopCar*>(self)->WatchForPerpetrators();
}
__attribute__((naked)) void NFS_THISCALL Update_431ef0(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P0\n\tleal 8(%%esp), %%esp\n\tret $4"
                 : : "i"(&CopCarUpdateEntry::Run));
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x0042f570, nfs::ai::WatchForPerps_42f570);
NFS_DIAGNOSTIC_CODE(0x0042f570, nfs::ai::WatchForPerps_42f570);
NFS_BIND_CODE(0x00431ef0, nfs::ai::Update_431ef0);
NFS_DIAGNOSTIC_CODE(0x00431ef0, nfs::ai::Update_431ef0);
