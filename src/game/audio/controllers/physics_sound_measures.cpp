#if defined(__x86_64__)
#include "game/audio/controllers/physics_sound_controller.h"
namespace nfs::audio {
int PhysicsSoundController::PackMeasures() { return PackPhysicsSoundMeasures(*this); }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/controllers/physics_sound_detail.h"
#include "game/audio/vehicle/eax_car.h"
#include "game/math/scalar/integer_conversion.h"

namespace nfs::audio {
using namespace physicsdetail;
namespace {
int Saturate(int value) {
    if (value < 0) return 0;
    return value > 0x7fff ? 0x7fff : value;
}
int TruncateLowWord(long double value) {
    // Native _ftol truncates to EDX:EAX; these callers inspect only EAX.
    return math::IntegerConversion::ToInt32(value);
}
int VelocityMeasure(void* owner, unsigned factor) {
    long double value = static_cast<const EaxCar*>(owner)->VelocityMagnitudeMph();
    value = __builtin_fabsl(value);
    value *= Constant(factor);
    value *= Constant(NFS_AT(rdata_008969BC));
    return Saturate(TruncateLowWord(value));
}
}

int PhysicsSoundController::PackMeasures() {
    // Each measure starts from a fresh owner, with its own wide root/product.
    base.output[0] = VelocityMeasure(base.owner, NFS_AT_INT(sharedFloatOneThirtieth));
    base.output[1] = VelocityMeasure(base.owner, NFS_AT_INT(sharedFloatOneSixtieth));
    base.output[2] = VelocityMeasure(base.owner, NFS_AT_INT(earlySharedFloat0p01));
    base.output[3] = VelocityMeasure(base.owner, NFS_AT_INT(sharedFloat0p007142857));
    const long double offset = Wide(Constant(NFS_AT(sharedFloat10000))) - At<float>(base.car, 0x64);
    base.output[4] = Saturate(TruncateLowWord(
        offset * Constant(NFS_AT(rdata_008970C8)) * Constant(NFS_AT(rdata_008969BC))));
    base.output[10] = sliding != 0 ? 0x7fff : 0;

    void* const record = At<void*>(base.owner, 0x34);
    int taken = 0;
    if (At<void*>(record, 0xcc) != nullptr) taken = 1;
    if (At<void*>(record, 0x110) != nullptr) ++taken;
    if (At<void*>(record, 0x154) != nullptr) ++taken;
    if (At<void*>(record, 0x198) != nullptr) ++taken;
    base.output[5] = TruncateLowWord(static_cast<long double>(taken) * Constant(NFS_AT(rdata_008969BC)));

    const unsigned selector = static_cast<unsigned>(At<int>(base.car, 0xc4)) - 1u;
    int wanted = selector > 5 ? 0 : (selector == 0 ? 0xfa0 : 0x7fff);
    int* const output = base.output;
    const int held = output[6];
    const int upper = __builtin_bit_cast(int, static_cast<unsigned>(held) + 0x3fffu);
    const int lower = __builtin_bit_cast(int, static_cast<unsigned>(held) - 0x3fffu);
    if (wanted > upper) wanted = upper;
    else if (wanted < lower) wanted = lower;
    output[6] = wanted;
    base.output[8] = 0;
    base.output[7] = 0;
    return wanted;
}
}  // namespace nfs::audio
#endif
