#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "core/hash.h"
#include "game/ai/vehicles/control_requests.h"

namespace nfs::ai {
namespace {
struct DrivingTable {
    unsigned char unk_00[0x38];
    void NFS_THISCALL (*reverse)(void*, unsigned);
    void NFS_THISCALL (*steering)(void*, unsigned);
    void NFS_THISCALL (*pedals)(void*, unsigned);
};
struct DrivingResetTable {
    unsigned char unk_00[0x50];
    unsigned NFS_THISCALL (*reset)(void*, unsigned);
};
struct ReverseControllerTable {
    unsigned char unk_00[0x0c];
    void NFS_THISCALL (*setMode)(void*, unsigned);
    unsigned unk_10;
    unsigned char NFS_THISCALL (*overrideEnabled)(void*);
};
struct DrivingAction {
    unsigned char unk_00[0x38];
    unsigned nameKey;
};
struct DrivingActionHolder {
    unsigned unk_00;
    DrivingAction* action;
};
template<class T> const volatile T* Table(void* object) {
    return *reinterpret_cast<const volatile T* const volatile*>(object);
}
static_assert(offsetof(DrivingTable, reverse) == 0x38);
static_assert(offsetof(DrivingTable, steering) == 0x3c);
static_assert(offsetof(DrivingTable, pedals) == 0x40);
static_assert(offsetof(DrivingResetTable, reset) == 0x50);
static_assert(offsetof(ReverseControllerTable, setMode) == 0x0c);
static_assert(offsetof(ReverseControllerTable, overrideEnabled) == 0x14);
static_assert(offsetof(DrivingAction, nameKey) == 0x38);
static_assert(offsetof(DrivingActionHolder, action) == 4);
}

void AIVehicle::OnDriving(unsigned request) {
    const VehicleDrivingSource source{this,
        [](void* p, unsigned word) { Table<DrivingTable>(p)->reverse(p, word); },
        [](void* p, unsigned word) { Table<DrivingTable>(p)->steering(p, word); },
        [](void* p, unsigned word) { Table<DrivingTable>(p)->pedals(p, word); }};
    DispatchVehicleDriving(request, source);
}

unsigned AIVehicle::ResetDriving() {
    const VehicleDrivingResetSource source{this, [](void* p, unsigned word) {
        void* const interface = driver::VehicleAI(p);
        return Table<DrivingResetTable>(interface)->reset(interface, word);
    }};
    return ResetVehicleDriving(source);
}

void AIVehicle::RequestReverse() { RequestVehicleControls(drivingRequests, 4); }
void AIVehicle::RequestSteering() { RequestVehicleControls(drivingRequests, 1); }
void AIVehicle::RequestPedals() { RequestVehicleControls(drivingRequests, 2); }

unsigned AIVehicle::ClearReverseOverride() {
    return ClearVehicleReverseOverride(reverseOverrideWord, field_a8, field_a7);
}

unsigned long long AIVehicle::PrepareReverseOverride(volatile unsigned& value) {
    const ReverseOverrideSource source{this,
        [](void* p) { return static_cast<volatile AIVehicle*>(p)->reverseController; },
        [](void* p) { return Table<ReverseControllerTable>(p)->overrideEnabled(p) != 0; },
        [](void* p) -> const void* { return const_cast<const ReverseControllerTable*>(Table<ReverseControllerTable>(p)); },
        [](void* p, const void* held, unsigned mode) { static_cast<const volatile ReverseControllerTable*>(held)->setMode(p, mode); }
    };
    const auto tail = PrepareVehicleReverseOverride(value, reverseOverrideWord, source);
    return static_cast<unsigned long long>(reinterpret_cast<unsigned>(tail.table)) << 32 |
           reinterpret_cast<unsigned>(tail.receiver);
}

int AIVehicle::IsCurrentGoal(const unsigned* goal) const {
    return VehicleGoalMatches(*goal, currentGoalKey);
}

unsigned* AIVehicle::ReadActionName(const volatile unsigned& output) {
    struct Context { AIVehicle* self; const volatile unsigned& output; } context{this, output};
    const VehicleActionNameSource source{&context,
        [](void* p, unsigned& key) {
            auto* c = static_cast<Context*>(p);
            const auto* const holder = static_cast<const volatile DrivingActionHolder*>(static_cast<volatile AIVehicle*>(c->self)->actionHolder);
            const volatile DrivingAction* const action = holder != nullptr ? holder->action : nullptr;
            if (!action) return false;
            key = action->nameKey;
            return true;
        },
        [](void*) { return HashString(nullptr); },
        [](void* p) { return reinterpret_cast<unsigned*>(static_cast<Context*>(p)->output); }};
    return ReadVehicleActionName(source);
}

}  // namespace nfs::ai
