#if defined(__x86_64__)
#include "game/ai/racing/vehicle_potential_services.h"
#include "game/ai/racing/potential_numeric_leaves.h"
#include "game/ai/racing/potential_arithmetic.h"
#include "game/car/physics/vehicle_grip_query.h"
namespace nfs::ai {
namespace {
const volatile float& Field(const void* p, unsigned offset) {
    return *reinterpret_cast<const volatile float*>(static_cast<const unsigned char*>(p) + offset);
}
struct GripState {
    const VehiclePotentialServices& services;
    PotentialAttributeHandle handles[4];
    int active = -1;
    void ReleaseAll() {
        while (active >= 0) {
            const int current = active--;
            try {
                services.release(services.context, handles[current]);
            } catch (...) {
                ReleaseAll();
                throw;
            }
        }
    }
    const void* Reference(unsigned key) {
        const void* value = services.handleValue(services.context, handles[0], key, 0);
        return value != nullptr ? value : services.defaultValue(services.context, 12);
    }
};
} // namespace
void* MeasureVehiclePotentialGrip(void* storage, void* object, const VehiclePotentialServices& services) {
    auto* const output = static_cast<car::VehicleGripResult*>(storage);
    *static_cast<volatile float*>(&output->tireGrip) = 0;
    *static_cast<volatile float*>(&output->loadedGrip) = 0;
    *static_cast<volatile unsigned char*>(&output->valid) = 0;
    auto* const vehicle = static_cast<potential_interfaces::Vehicle*>(object);
    auto* const part =
        static_cast<potential_interfaces::Speed*>(services.findSpeed(services.context, vehicle->interfaces));
    if (part == nullptr)
        return output;
    GripState state{services, {}, -1};
    try {
        services.copyVehicle(services.context, state.handles[0], vehicle->table->attributes(vehicle));
        state.active = 0;
        services.bind(services.context, state.handles[1], state.Reference(0xafa210f0u),
                      PotentialAttributeClass::Chassis);
        state.active = 1;
        services.bind(services.context, state.handles[2], state.Reference(0xbd38d1cau),
                      PotentialAttributeClass::Tires);
        state.active = 2;
        services.bind(services.context, state.handles[3], state.Reference(0x7c90bb38u),
                      PotentialAttributeClass::Body);
        math::WithPrecision([&]<class Real>() {
            using A = potential_detail::Arithmetic<Real>;
            const auto second = A::Load(Field(state.handles[2].base, 0x3c));
            const auto first = A::Load(Field(state.handles[2].base, 0x38));
            const float scale = Field(state.handles[3].base, 0xf0);
            volatile float roundedFirst = static_cast<float>(first);
            state.active = 3;
            const auto selected = first < second ? A::Load(roundedFirst) : second;
            const void* const vehicleBase = state.handles[0].base;
            *static_cast<volatile float*>(&output->tireGrip) = static_cast<float>(selected);
            const float load = static_cast<float>(part->table->maximum(part));
            auto scaled = PotentialScaledPartLoad(state.handles[1].base, load);
            scaled = A::DivideMemory(scaled, Field(vehicleBase, 0x38));
            *static_cast<volatile unsigned char*>(&output->valid) = 1;
            state.active = 2;
            scaled = A::Negate(scaled);
            scaled = A::AddMemory(scaled, scale);
            scaled = A::DivideMemory(scaled, scale);
            scaled = A::MultiplyMemory(scaled, *static_cast<volatile float*>(&output->tireGrip));
            *static_cast<volatile float*>(&output->loadedGrip) = static_cast<float>(scaled);
        });
        services.release(services.context, state.handles[3]);
        state.ReleaseAll();
    } catch (...) {
        state.ReleaseAll();
        throw;
    }
    return output;
}
} // namespace nfs::ai
#endif
