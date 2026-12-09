#include "game/render/scene/vehicle_effect_scale.h"

namespace nfs::render {
// The i686 data owner at8F2260 supplies this same initial scale and spare word.
constinit VehicleEffectScaleStorage vehicleEffectScaleStorage{1.0f,0u};
}
