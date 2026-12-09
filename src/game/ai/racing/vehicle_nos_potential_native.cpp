#if defined(__x86_64__)
#include "game/ai/racing/vehicle_potential_services.h"
#include "game/ai/racing/potential_numeric_leaves.h"
#include "game/ai/racing/potential_arithmetic.h"
namespace nfs::ai {
void* MeasureVehiclePotentialNos(float* output, void* object, const VehiclePotentialServices& services) {
    auto* const vehicle = static_cast<potential_interfaces::Vehicle*>(object);
    PotentialAttributeHandle handle;
    bool armed = false;
    try {
        void* const collection = vehicle->table->attributes(vehicle);
        const void* value = services.value(services.context, collection, 0xb1669f64u, 0);
        if (value == nullptr)
            value = services.defaultValue(services.context, 12);
        services.bind(services.context, handle, value, PotentialAttributeClass::Nitrous);
        auto* const firstTable = vehicle->table;
        armed = true;
        void* step = firstTable->step(vehicle);
        const math::Calculation first = PotentialNosFirst(handle.base, step);
        math::WithPrecision([&]<class Real>() {
            using A = potential_detail::Arithmetic<Real>;
            const auto minimum = A::SubtractMemory(first, 1);
            *static_cast<volatile float*>(output) = minimum > 0 ? static_cast<float>(minimum) : 0.0f;
        });
        step = vehicle->table->step(vehicle);
        *static_cast<volatile float*>(output + 1) = static_cast<float>(PotentialNosSecond(handle.base, step));
        armed = false;
        services.release(services.context, handle);
    } catch (...) {
        if (armed) {
            armed = false;
            services.release(services.context, handle);
        }
        throw;
    }
    return output;
}
} // namespace nfs::ai
#endif
