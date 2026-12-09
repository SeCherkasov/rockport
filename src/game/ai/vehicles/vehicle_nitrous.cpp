#include "game/ai/vehicles/vehicle_nitrous_control.h"
#include "game/math/legacy/lengthof.h"
#include "core/original.h"
#include <cstring>

#if defined(__i386__)
#include "game/ai/vehicles/aivehicle.h"
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
#endif

namespace nfs::ai {
namespace {
template<class Function>
Function* Slot(void* receiver, unsigned index) {
    return reinterpret_cast<Function*>((*static_cast<void***>(receiver))[index]);
}
using Get = void* NFS_THISCALL(void*);
using Speed = math::Calculation NFS_THISCALL(void*);
using Tell = void NFS_THISCALL(void*, unsigned char);

void* Simable(void* ai) { return Slot<Get>(ai, 2)(ai); }

bool HasReach(void* ai, void* aim, bool loose, float speed) {
    float destination[3];
    std::memcpy(destination, Slot<Get>(ai, 17)(ai), sizeof destination);
    void* const car = Simable(ai);
    const auto* position = static_cast<const float*>(Slot<Get>(car, 3)(car));
    float delta[3];
    for (unsigned i = 0; i < 3; ++i) delta[i] = destination[i] - position[i];
    math::LengthOf_410180(delta);
    const auto* facing = static_cast<const float*>(Slot<Get>(aim, 9)(aim));
    const float reach = math::WithPrecision([&]<class Real>() -> float {
        return (Real(delta[2]) * facing[2] + Real(delta[1]) * facing[1]) +
                Real(delta[0]) * facing[0];
    });
    const auto length = math::LengthOf_410180(delta);
    return math::WithPrecision([&]<class Real>() {
        const Real factor = loose ? Real(0x1.99999ap-1f) : Real(0x1.e66666p-1f);
        return Real(length) * factor * Real(speed) < reach;
    });
}
}

void UpdateVehicleNitrous(void* ai, void* volatile& controller, void* (*findAim)(void*)) {
    void* const initialController = controller;
    const auto* config = static_cast<const unsigned char*>(Slot<Get>(initialController, 2)(initialController));
    const bool loose = config[0x21] != 0;
    void* const car = Simable(ai);
    const float now = static_cast<float>(Slot<Speed>(car, 36)(car));
    const float wanted = static_cast<float>(Slot<Speed>(ai, 13)(ai));
    bool engage = false;
    if (wanted > (loose ? 25.000002f : 33.333336f) &&
        now > (loose ? 13.888889f : 22.222223f) &&
        math::WithPrecision([&]<class Real>() {
            return Real(wanted) - now > Real(loose ? 2.777778f : 16.666668f);
        })) {
        if (void* aim = findAim(Simable(ai))) engage = HasReach(ai, aim, loose, now);
    }
    void* const target = controller;
    Slot<Tell>(target, 8)(target, engage);
}

#if defined(__i386__)
void AIVehicle::UpdateNitrous() {
    UpdateVehicleNitrous(reinterpret_cast<unsigned char*>(this) + 0x4c, field_e0,
        [](void* car) {
            void* const map = *(static_cast<void**>(car) + 1);
            return stl::SortedFindValue8(map, CodeAddress(0x004039f0u));
        });
}
#endif
}
