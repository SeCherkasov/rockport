#include "game/car/physics/rbvehicle.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
template <class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template <class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using TestFn = bool NFS_THISCALL(void* object);
using OwnerFn = void* NFS_THISCALL(void* part);
using CountFn = unsigned NFS_THISCALL(void* part);
}

// The incoming F32 cell is borrowed across both stages. No value-typed
// float stage boundary may introduce an earlier evaluation or rounding.
void RBVehicle::AdvanceCountdown(const float& step) {
    void* const self = this;
    auto* const obj = this;
    if (obj->penetrationSourceWord != 0) {
        const long double now = ::nfs::sim::SimulationClock::ElapsedSeconds();
        if (static_cast<long double>(obj->field_17c) +
                Global<const float>(NFS_AT(sharedUnitAndBaseInterface)) <
            now) {
            const long double left =
                static_cast<long double>(obj->field_178) - step;
            obj->field_178 = static_cast<float>(left);
            if (left <= Global<const float>(NFS_AT(sharedFloatZero))) {
                ::nfs::StoreWord(self, 0x178u, 0u);
                obj->penetrationSourceWord = 0u;
            }
        }
    }
}

// Keep the first part as an existence test, then reload it only after the
// body and owner callbacks. The reloaded receiver is held for both counts.
void RBVehicle::UpdateIdleTime(const float& step) {
    void* const self = this;
    auto* const obj = this;
    void* const part = obj->field_13c;
    if (part != nullptr) {
        void* const body = obj->field_138;
        if (Slot<TestFn>(body, 0x7c)(body)) {
            void* const link = static_cast<unsigned char*>(self) + 0x48;
            void* const owner = Slot<OwnerFn>(link, 0x4)(link);
            if (!Slot<TestFn>(owner, 0x24)(owner)) {
                void* const again = obj->field_13c;
                const unsigned half = Slot<CountFn>(again, 0x8)(again) >> 1;
                if (Slot<CountFn>(again, 0x4c)(again) > half) {
                    At<float>(self, 0x154) = static_cast<float>(
                        static_cast<long double>(step) +
                        At<float>(self, 0x154));
                    return;
                }
            }
        }
    }
    At<unsigned>(self, 0x154) = 0u;
}

// Original68BC80: ECX is the full RBVehicle; one F32 word, void, RET4.
// Countdown is stored as F32 before the comparison of its wide value.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL RBVehicle::Simulate(RBVehicle* self, float step) {
    self->field_15c = self->field_15c + 1;
    self->AdvanceCountdown(step);
    self->UpdateIdleTime(step);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0068bc80, nfs::car::RBVehicle::Simulate);
NFS_DIAGNOSTIC_CODE(0x0068bc80, nfs::car::RBVehicle::Simulate);
