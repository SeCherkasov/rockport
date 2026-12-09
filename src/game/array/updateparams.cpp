#include "game/sim/cinematic_storage.h"
#include "game/audio/state/vehicle_sound_registries.h"
#include "game/audio/state/listener_vectors.h"
#include "game/sim/world.h"
#include "game/audio/legacy/cstatemgr_base.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/array/cstatemgr_carstate.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* PickBetterOfTwo_4b0790(void* subject, unsigned char alternate, int* chosen);
}  // namespace nfs::audio
namespace nfs::math {
long double Distance3(const float* a, const float* b);
}  // namespace nfs::math


namespace nfs::array {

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

using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// ---------------------------------------------------------------------------

// 0x004E6330 (CSTATEMGR_CarState::UpdateParams in the reference map).
// Thiscall (self, step), `ret 0x4`, ending in the base manager's update with
// the same step. Every registered car of this manager's kind is matched with
// the state object that follows it (the chain from +0x10, linked at +0x04);
// a state is dropped when its car goes out of range, and a car that comes in
// range without one is given one.
using ClosestPlayerFn = void*(void* subject, unsigned char alternate,
                              int* chosen);
using DistanceFn = long double(const float* a, const float* b);

void NFS_THISCALL UpdateParams_4e6330(void* self, unsigned step) {
    auto* const cstatemgr_car_state = static_cast<::nfs::array::CSTATEMGR_CarState*>(self);
    auto& connections = ::nfs::audio::CarSoundConnectionRegistry();
    for (void** at = reinterpret_cast<void**>(connections.data);
         at != reinterpret_cast<void**>(connections.data) + connections.count;
         ++at) {
        void* const entry = *at;
        if (At<unsigned char>(entry, 0x11u) == 0u) {
            continue;
        }
        void* const car = At<void*>(entry, 0x14u);
        if (car == nullptr) {
            continue;
        }
        const unsigned kind = cstatemgr_car_state->field_1c;
        if (At<unsigned>(car, 0x228u) != kind) {
            continue;
        }

        // 0x004E637A: the state that follows this car, if any.
        void* state = cstatemgr_car_state->field_10;
        while (state != nullptr && (At<unsigned char>(state, 0x38u) == 0u ||
                                    At<void*>(state, 0x34u) != car)) {
            state = At<void*>(state, 0x4u);
        }

        // 0x004E6394. A car without the flag at +0x22C is only watched while
        // the world at 0x009885C8 says so, and then only for kinds 1 and 2.
        if (At<unsigned char>(car, 0x22cu) == 0u) {
            void* const world = Global<void*>(::nfs::sim::CinematicDirectorAddress());
            if ((kind != 1u && kind != 2u) || world == nullptr ||
                Slot<unsigned char NFS_THISCALL(void*)>(world, 0x3cu)(
                    world) == 0u) {
                if (state != nullptr) {
                    Slot<PlainFn>(state, 0x1cu)(state);
                }
                continue;
            }
        }

        // 0x004E63CC. Mask 0x5 with `jp`: only "strictly less" is near.
        float* const position = &At<float>(car, 0x40u);
        int chosen = 0;
        ::nfs::Named<ClosestPlayerFn>(&::nfs::audio::PickBetterOfTwo_4b0790)(position, 1u, &chosen);
        const float* const player = reinterpret_cast<const float*>(
            NFS_ADDR(::nfs::audio::ListenerVectors().points) + static_cast<unsigned>(chosen) * 0x10u);
        const bool near = ::nfs::Named<DistanceFn>(&::nfs::math::Distance3)(
                              position, player) < cstatemgr_car_state->field_20;
        if (state != nullptr) {
            if (!near) {
                Slot<PlainFn>(state, 0x1cu)(state);
            }
            continue;
        }
        if (!near) {
            continue;
        }
        void* const made =
            Slot<void* NFS_THISCALL(void*, void*)>(self, 0xcu)(self, car);
        if (made == nullptr) {
            continue;
        }
        if (cstatemgr_car_state->field_1c == 2u &&
            ::nfs::sim::SimulationWorld::UserMode() == 1u) {
            continue;
        }
        Slot<void NFS_THISCALL(void*, void*)>(made, 0xcu)(made, car);
    }
    ::nfs::audio::CSTATEMGR_Base::UpdateParams(
        static_cast<::nfs::audio::CSTATEMGR_Base*>(self), step);
}

}  // namespace nfs::array

NFS_BIND_CODE(0x004e6330, nfs::array::UpdateParams_4e6330);
NFS_DIAGNOSTIC_CODE(0x004e6330, nfs::array::UpdateParams_4e6330);
NFS_BIND_CODE(0x004ebc60, nfs::array::UpdateParams_4e6330);
NFS_DIAGNOSTIC_CODE(0x004ebc60, nfs::array::UpdateParams_4e6330);
