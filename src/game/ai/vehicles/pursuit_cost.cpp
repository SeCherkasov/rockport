#include "game/race/status/race_publication.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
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
using PursuitCostGetFn = void* NFS_THISCALL(void* self);
using PursuitCostAddFn = void NFS_THISCALL(void* self, int cost);
} // namespace

struct AIVehicle::PursuitCost {
    void* state;
    void* pursuit;
    int cost;

    bool AdmitRace() {
        void* const event = At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);
        const bool typed = event != nullptr &&
            static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(event)->RaceType()) == 8;
        // RaceType can replace the active race; sample the current one afterwards.
        return At<int>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1964) == 2 || typed;
    }

    void Apply() {
        // Preserve the original 32-bit ADD even across signed overflow.
        const unsigned updatedCost = At<unsigned>(state, 0x20) + static_cast<unsigned>(cost);
        ::nfs::StoreWord<unsigned>(state, 0x20, updatedCost);
        Slot<PursuitCostAddFn>(pursuit, 0xf4)(pursuit, cost);
    }
};

// 0x00409410: the native receiver is the state port, not the whole vehicle.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL AIVehicle::AddCostToPursuitState(void* borrowedState, int cost) {
    if (Global<void*>(::nfs::race::PublishedRaceStatus::Address()) == nullptr) {
        return;
    }
    auto* const vehicle = reinterpret_cast<AIVehicle*>(
        static_cast<unsigned char*>(borrowedState) - 0x70c);
    void* const pursuit = Slot<PursuitCostGetFn>(vehicle, 0xa0)(vehicle);
    if (pursuit == nullptr) {
        return;
    }
    PursuitCost operation{borrowedState, pursuit, cost};
    if (operation.AdmitRace()) {
        operation.Apply();
    }
}
} // namespace nfs::ai

NFS_BIND_CODE(0x00409410, nfs::ai::AIVehicle::AddCostToPursuitState);
NFS_DIAGNOSTIC_CODE(0x00409410, nfs::ai::AIVehicle::AddCostToPursuitState);
