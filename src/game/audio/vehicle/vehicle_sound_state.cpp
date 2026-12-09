#include "game/audio/state/vehicle_sound_registries.h"
#include "game/audio/vehicle/vehicle_sound_state.h"
#include "game/audio/vehicle/wheel_surface_handle.h"

namespace nfs::audio {

attrib::CollectionHandle* VehicleSoundState::BindWheelTerrain(attrib::CollectionHandle* result, unsigned index) {
    attrib::Collection* const collection = wheels[index].current.collection;
    handles::InitializeWithFallback(*result, collection, 0xfc);
    return result;
}

attrib::CollectionHandle* VehicleSoundState::BindPreviousWheelTerrain(attrib::CollectionHandle* result, unsigned index) {
    attrib::Collection* const collection = wheels[index].previous.collection;
    handles::InitializeWithFallback(*result, collection, 0xfc);
    return result;
}

int VehicleSoundState::WheelsOnGround() const {
    int held = 0;
    for (unsigned slot = 0; slot < 4; ++slot) if (wheels[slot].grounded != 0) ++held;
    return held;
}

VehicleSoundState* VehicleSoundState::Find(void* registryKey) {
    const auto& registry = PlayerCarSoundRegistry();
    const unsigned* const first = registry.data;
    const unsigned* const last = first + static_cast<unsigned>(registry.count);
    for (const unsigned* slot = first; slot != last; ++slot) {
        VehicleSoundState* const item = reinterpret_cast<VehicleSoundState*>(*slot);
        if (item->field_230 == registryKey) return item;
    }
    return nullptr;
}
}  // namespace nfs::audio
