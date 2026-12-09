#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/vehicle/eax_car.h"
#include "game/audio/vehicle/vehicle_sound_state.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
// 0x004d5bd0: every product, the two sums, sqrt and unit conversion stay wide.
long double EaxCar::VelocityMagnitudeMph() const {
    const auto* const source = record;
    const long double z = __builtin_bit_cast(float, source->field_58);
    const long double y = source->field_54;
    const long double x = source->field_50;
    return ::nfs::SquareRoot((x * x + y * y) + z * z) *
           *reinterpret_cast<const float*>(NFS_AT(sharedMilesPerHourPerMetrePerSecond));
}

long double NFS_THISCALL EaxCar_GetVelocityMagnitudeMPH(void* self) {
    return static_cast<const EaxCar*>(self)->VelocityMagnitudeMph();
}
}  // namespace nfs::audio
NFS_BIND_CODE(0x004d5bd0, nfs::audio::EaxCar_GetVelocityMagnitudeMPH);
NFS_DIAGNOSTIC_CODE(0x004d5bd0, nfs::audio::EaxCar_GetVelocityMagnitudeMPH);
