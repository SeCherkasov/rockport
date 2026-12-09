#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/ai/ai_asset_names.h"
#include "game/ai/navigation/aiactiontraffic.h"
#include "game/car/original_data/vehicle_registry_storage.h"
#include "game/math/transforms/identity_transform.h"
#include "game/ai/navigation/traffic_navigation.h"
#include "game/ai/navigation/traffic_action_interfaces.h"
#include "game/sim/physics/collision_events.h"
#include "game/ai/goals/aiaction.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::attrib {
long double Sim_DistanceToCamera(const void*);
struct CollectionHandle;
struct Lookup_410320;
template<class T> CollectionHandle* NFS_THISCALL HandleBindByKey(
    CollectionHandle*, unsigned, unsigned, void*);
}
namespace nfs::stl { void* FindPairByKey_5d51f0(const void*, const void*, unsigned); }
namespace nfs::message {
struct Post3_41ceb0;
template<class T> unsigned Post3(unsigned, unsigned, unsigned, unsigned, unsigned);
}
namespace nfs::ai {
void NFS_THISCALL MessageSetSpeed_406a90(void*, void*);
__attribute__((noipa)) void NFS_THISCALL OnAccident_420040(void*, unsigned, unsigned, const void*);
namespace {
using namespace traffic;

template<class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void PublishScaled(volatile float& destination, float source) {
    const long double scaled = static_cast<long double>(source) *
        static_cast<long double>(NFS_OBJ(sharedMetresPerSecondPerMilePerHour));
    asm volatile("fstps %0" : "=m"(destination) : "t"(scaled) : "st", "memory");
}

struct Construction {
    AIActionTraffic* action;
    void* const* const* ownerCell;
    unsigned priority;
    volatile int credit;
    void* allocation;
};
void ReleaseConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.credit == 1) {
        state.credit = 0;
        memory::AttributeAllocation::FreeAccounted(state.allocation, 0x14);
    }
    if (state.credit == 0) {
        state.credit = -1;
        reinterpret_cast<AIAction*>(state.action)->Destroy();
    }
}

// Native 41ff15..41ff46: sender/hash cells span Hash; the complete Post3
// packet remains pending across subscription publication and Account.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void RegisterSpeedMessage(AIActionTraffic* action) {
    asm volatile(
        "mov %[action],%%esi\n\t"
        "mov 60(%%esi),%%ecx\n\tmov (%%ecx),%%eax\n\tcall *4(%%eax)\n\t"
        "mov %%eax,%%ecx\n\tmov (%%ecx),%%eax\n\tcall *112(%%eax)\n\t"
        "push %%eax\n\tpush %%ecx\n\t"
        "push %[name]\n\tcall %P[hash]\n\tadd $4,%%esp\n\t"
        "mov %%eax,(%%esp)\n\tpush $0\n\tpush %[handler]\n\tpush %%esi\n\t"
        "call %P[subscribe]\n\t"
        "push $1\n\tpush $20\n\tmov %%eax,100(%%esi)\n\t"
        "call %P[account]\n\tadd $28,%%esp"
        : : [action] "m"(action), [name] "i"(NFS_AT(aiActionName)),
            [hash] "i"(&::nfs::HashString), [handler] "i"(&MessageSetSpeed_406a90),
            [subscribe] "i"(&message::Post3<message::Post3_41ceb0>),
            [account] "i"(&memory::AttributeAllocation::AdjustAccountedBytes)
        : "eax", "ecx", "edx", "esi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void ConstructTraffic(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* action = state.action;
    // Base receives copies of both original words, before its callbacks.
    void* const* owner = *reinterpret_cast<void* const* const volatile*>(state.ownerCell);
    AIAction::Initialize(action, reinterpret_cast<const unsigned*>(owner), state.priority);
    action->InitializeTrafficLayout();
    state.credit = 0;
    action->RegisterCollisionListener();
    owner = *reinterpret_cast<void* const* const volatile*>(state.ownerCell);
    action->BindTrafficComponents(owner);
    RegisterSpeedMessage(action);
    state.allocation = memory::AttributeAllocation::Current()->Allocate(0x14, nullptr);
    state.credit = 1;
    void* result = nullptr;
    if (state.allocation != nullptr) {
        result = attrib::HandleBindByKey<attrib::Lookup_410320>(
            static_cast<attrib::CollectionHandle*>(state.allocation), 0xeec2271a, 0, nullptr);
    }
    action->levels = result;
    action->resetCount = 0;
    state.credit = -1;
}
}  // namespace

AIActionTraffic* AIActionTraffic::Construct(void* storage, void* const* const& owner,
                                           unsigned priority) {
    Construction state{static_cast<AIActionTraffic*>(storage), &owner, priority, -1, nullptr};
    platform::RunWithRuntimeCleanup(ConstructTraffic, ReleaseConstruction, &state);
    return state.action;
}
void AIActionTraffic::InitializeTrafficLayout() {
    listenerTable = NFS_AT(sharedBaseCollisionListenerTable);
    field_0 = NFS_AT(rdata_00891000, 0xc);
    field_8 = NFS_AT(rdata_00891000, 4);
    listenerTable = NFS_AT(rdata_00891000);
    collisionEnabled = 0;
    collisionReported = 0;
    overrideSpeed = 0;
    CopyWords(&field_6c, ::nfs::math::IdentityTransform(), 16);
    accidentState = 0;
    accidentTimer = 0.0f;
}
void AIActionTraffic::RegisterCollisionListener() {
    void* const face = actor;
    const auto* kind = static_cast<const volatile unsigned*>(traffic::TableOf<traffic::ActorTable>(face).kind(face));
    specialDriver = NFS_OBJ(tractorVehicleKindHash) == *kind;
    sim::CollisionEvents::AddListener(static_cast<unsigned char*>(static_cast<void*>(this)) + 0x48, owner, reinterpret_cast<const char*>(NFS_AT(trafficActionName)));
}
void AIActionTraffic::BindTrafficComponents(void* const* record) {
    void* holder = *reinterpret_cast<void* const volatile*>(record);
    navigator = traffic::TableOf<traffic::OwnerTable>(holder).navigator(holder);
    holder = *reinterpret_cast<void* const volatile*>(record);
    controller = stl::SortedFindValue8(At<void*>(holder, 4), CodeAddress(0x00403f90));
    minimumSpeed = __builtin_bit_cast(float, 0x417a5639u);
    maximumSpeed = __builtin_bit_cast(float, 0x41c4b176u);
}
bool AIActionTraffic::IsFinished() {
    void* face = vehicle;
    if (face == nullptr || traffic::TableOf<traffic::VehicleTable>(face).road(face) == nullptr) return false;
    face = vehicle;
    void* road = traffic::TableOf<traffic::VehicleTable>(face).road(face);
    return traffic::TableOf<traffic::RoadTable>(road).finished(road) != 0;
}
void AIActionTraffic::SetSpeedMessage(void* const& messageCell) {
    void* const face = actor;
    if (face == nullptr) return;
    void* identity = traffic::TableOf<traffic::ActorTable>(face).identity(face);
    // The message pointer is captured only after the first virtual callback.
    auto* message = static_cast<traffic::SpeedMessage*>(
        *reinterpret_cast<void* const volatile*>(&messageCell));
    const unsigned wanted = message->key;
    if (wanted != traffic::TableOf<traffic::IdentityTable>(identity).key(identity)) return;
    PublishScaled(minimumSpeed, message->minimum);
    PublishScaled(maximumSpeed, message->maximum);
    overrideSpeed = message->overrideSpeed != 0;
}
void AIActionTraffic::RefreshTrafficComponent(void* event) {
    void* kind = At<void*>(event, 0);
    if (kind == Global<void*>(NFS_AT(bss_0092C5E0))) {
        navigator = stl::SortedFindValue8(At<void*>(owner, 4), CodeAddress(0x004039f0));
        return;
    }
    if (kind == Global<void*>(NFS_AT(bss_009261B8)))
        controller = stl::SortedFindValue8(At<void*>(owner, 4), CodeAddress(0x00403f90));
}
void AIActionTraffic::Begin() {
    EnableTrafficDriving();
    accidentState = 0;
    accidentTimer = 0.0f;
    UpdateTrafficNavigation(this, 30.0f);
    RestoreLevelSpeeds();
}
void AIActionTraffic::EnableTrafficDriving() {
    void* face = vehicle;
    auto* tuning = static_cast<traffic::Tuning*>(traffic::TableOf<traffic::VehicleTable>(face).tuning(face));
    tuning->traffic = 1;
    face = vehicle;
    tuning = static_cast<traffic::Tuning*>(traffic::TableOf<traffic::VehicleTable>(face).tuning(face));
    tuning->avoidance = 1;
    face = vehicle;
    traffic::TableOf<traffic::VehicleTable>(face).mode(face, 2);
}
void AIActionTraffic::RestoreLevelSpeeds() {
    void* face = vehicle;
    const long double speed = traffic::TableOf<traffic::VehicleTable>(face).speed(face);
    if (speed <= static_cast<long double>(NFS_OBJ(sharedFloatZero))) return; // Unordered continues.
    face = vehicle;
    if (face == nullptr || traffic::TableOf<traffic::VehicleTable>(face).road(face) == nullptr) return;
    face = vehicle;
    void* road = traffic::TableOf<traffic::VehicleTable>(face).road(face);
    if (traffic::TableOf<traffic::RoadTable>(road).finished(road) != 0) return;
    auto* link = static_cast<traffic::Levels*>(levels);
    PublishScaled(minimumSpeed, link->data->minimum);
    PublishScaled(maximumSpeed, link->data->maximum);
}
void AIActionTraffic::OnAccident(unsigned other, const void* probe) {
    // Native 420041 holds this word across the camera callback, independently
    // of any later writes to the original incoming packet.
    unsigned heldOther = other;
    asm volatile("" : "+r"(heldOther) : : "memory");
    if (heldOther == At<unsigned>(owner, 8)) return;
    const long double distance = attrib::Sim_DistanceToCamera(probe);
    if (distance > static_cast<long double>(NFS_OBJ(sharedFloat80)) || heldOther == 0) return;
    void* otherVehicle = FindAccidentVehicle(heldOther);
    if (otherVehicle == nullptr) return;
    const long double speed = traffic::TableOf<traffic::OtherVehicleTable>(otherVehicle).speed(otherVehicle);
    if (speed < static_cast<long double>(NFS_OBJ(rdata_00891300)) && accidentState == 2) return;
    const int kind = traffic::TableOf<traffic::OtherVehicleTable>(otherVehicle).kind(otherVehicle);
    if (kind != 0 && (kind <= 1 || kind > 3)) return;
    EnterAccidentState();
}
void* AIActionTraffic::FindAccidentVehicle(unsigned other) {
    auto* table = Global<unsigned char*>(NFS_AT(bss_0092FEB0, 4));
    auto* end = table + Global<unsigned>(NFS_AT(bss_0092FEB0, 0xc)) * 8u;
    void* node = stl::FindPairByKey_5d51f0(table, end, other);
    if (node == nullptr) return nullptr;
    void* object = At<void*>(node, 4);
    if (object == nullptr) return nullptr;
    return stl::SortedFindValue8(At<void*>(object, 4), CodeAddress(0x004040e0));
}
void AIActionTraffic::EnterAccidentState() {
    if (specialDriver != 0) { accidentState = 2; accidentTimer = 0.0f; }
    else { accidentState = 1; accidentTimer = 3.0f; }
}
void AIActionTraffic::OnCollision(void* const& collisionCell) {
    void* const face = actor;
    if (traffic::TableOf<traffic::ActorTable>(face).mode(face) == 2) return;
    auto* collision = static_cast<traffic::Collision*>(
        *reinterpret_cast<void* const volatile*>(&collisionCell));
    if ((collision->kind & 7u) != 1u) return;
    // The physical third word is the whole collision; the point is the unused
    // second word. Do not exchange them despite the legacy parameter names.
    OnAccident_420040(this, collision->first, reinterpret_cast<unsigned>(&collision->point), collision);
    OnAccident_420040(this, collision->second, reinterpret_cast<unsigned>(&collision->point), collision);
}

struct TrafficActionEntries {
    static void* Construct(AIActionTraffic* action, void* const* const* owner, unsigned priority) {
        return AIActionTraffic::Construct(action, *owner, priority);
    }
    static void SetSpeed(AIActionTraffic* action, void* const* message) { action->SetSpeedMessage(*message); }
    static void Collision(void* listener, void* const* collision) {
        auto* action = reinterpret_cast<AIActionTraffic*>(static_cast<unsigned char*>(listener) - 0x48);
        action->OnCollision(*collision);
    }
};

// These fronts borrow the original incoming pointer cells across callbacks.
__attribute__((naked)) void* NFS_THISCALL Construct_41fe30(void*, void* const*, unsigned) {
    asm volatile("push 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "lea 8(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $8"
                 :: "i"(&TrafficActionEntries::Construct));
}
__attribute__((naked)) void NFS_THISCALL MessageSetSpeed_406a90(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&TrafficActionEntries::SetSpeed));
}
__attribute__((naked)) void NFS_THISCALL OnCollision_420130(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&TrafficActionEntries::Collision));
}
bool NFS_THISCALL IsFinished_4068f0(void* self) { return static_cast<AIActionTraffic*>(self)->IsFinished(); }
__attribute__((noipa)) void NFS_THISCALL OnAccident_420040(void* self, unsigned other, unsigned, const void* probe) {
    static_cast<AIActionTraffic*>(self)->OnAccident(other, probe);
}
void NFS_THISCALL BeginAction_420180(void* self, unsigned) { static_cast<AIActionTraffic*>(self)->Begin(); }
void NFS_THISCALL AIActionTraffic_OnBehaviorChange(void* self, void* event) {
    static_cast<AIActionTraffic*>(self)->RefreshTrafficComponent(event);
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x004068f0, nfs::ai::IsFinished_4068f0);
NFS_DIAGNOSTIC_CODE(0x004068f0, nfs::ai::IsFinished_4068f0);
NFS_BIND_CODE(0x00406a90, nfs::ai::MessageSetSpeed_406a90);
NFS_DIAGNOSTIC_CODE(0x00406a90, nfs::ai::MessageSetSpeed_406a90);
NFS_BIND_CODE(0x004117d0, nfs::ai::AIActionTraffic_OnBehaviorChange);
NFS_DIAGNOSTIC_CODE(0x004117d0, nfs::ai::AIActionTraffic_OnBehaviorChange);
NFS_BIND_CODE(0x0041fe30, nfs::ai::Construct_41fe30);
NFS_DIAGNOSTIC_CODE(0x0041fe30, nfs::ai::Construct_41fe30);
NFS_BIND_CODE(0x00420040, nfs::ai::OnAccident_420040);
NFS_DIAGNOSTIC_CODE(0x00420040, nfs::ai::OnAccident_420040);
NFS_BIND_CODE(0x00420130, nfs::ai::OnCollision_420130);
NFS_DIAGNOSTIC_CODE(0x00420130, nfs::ai::OnCollision_420130);
NFS_BIND_CODE(0x00420180, nfs::ai::BeginAction_420180);
NFS_DIAGNOSTIC_CODE(0x00420180, nfs::ai::BeginAction_420180);
