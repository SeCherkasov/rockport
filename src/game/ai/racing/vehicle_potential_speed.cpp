#include "game/ai/racing/vehicle_potential_services.h"
namespace nfs::ai {
bool ReadVehiclePotentialSpeed(void* object, math::Calculation& value,
                               const VehiclePotentialServices& services) {
    if (object == nullptr)
        return false;
    auto* const vehicle = static_cast<potential_interfaces::Vehicle*>(object);
    auto* const speed =
        static_cast<potential_interfaces::Speed*>(services.findSpeed(services.context, vehicle->interfaces));
    if (speed == nullptr)
        return false;
    value = speed->table->maximum(speed);
    return true;
}
} // namespace nfs::ai
