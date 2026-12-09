#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/car/parts/car_part_culler.h"
#include "game/car/parts/car_part_cull_geometry.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include <bit>
#include <cstdint>

namespace nfs::math { void NormaliseThree(float*, const float*); }

namespace nfs::car {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

long double SquareRoot(long double value) {
    long double result;
    asm("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

void NormalizeDirections(CarPartCullGeometry::Row& set) {
    auto address = reinterpret_cast<std::uintptr_t>(&set.directions[0]);
    for (unsigned done = 0; std::bit_cast<int>(done) < set.directionCount;
         ++done, address += sizeof(CarPartCullGeometry::Direction)) {
        auto& direction = *reinterpret_cast<CarPartCullGeometry::Direction*>(address);
        const long double z = direction.xyz[2];
        const long double y = direction.xyz[1];
        const long double x = direction.xyz[0];
        const long double length = SquareRoot((x * x + y * y) + z * z);
        const long double drift = __builtin_fabsl(
            static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) - length);
        if (drift > static_cast<long double>(NFS_OBJ(earlySharedFloat0p01))) {
            math::NormaliseThree(direction.xyz, direction.xyz);
        }
    }
}

// Native reads Y and Z before publishing raw X: source can overlap the part.
// Keep their x87 loads/stores so signalling values and F32 rounding agree.
void PublishPosition(CarPartCuller& part, const float* source) {
    asm volatile("flds 4(%[source])\n\tflds 8(%[source])\n\t"
                 "mov 0(%[source]),%%eax\n\tfxch %%st(1)\n\t"
                 "mov %%eax,0(%[part])\n\tfstps 4(%[part])\n\t"
                 "fstps 8(%[part])"
                 : : [source] "r"(source), [part] "r"(&part)
                 : "eax", "st", "st(1)", "memory");
}
}  // namespace

CarPartCuller& CarPartCuller::PartAt(unsigned index) {
    const auto address = reinterpret_cast<std::uintptr_t>(this) + (index << 5);
    return *reinterpret_cast<CarPartCuller*>(address);
}

void CarPartCuller::InitializePart(InitializationArguments& arguments) {
    const unsigned index = arguments.index;
    CarPartCuller& part = PartAt(index);
    NormalizeDirections(CarPartCullGeometry::UncheckedRow(index));
    // The callback may replace the original second incoming formal.
    const float* const source = arguments.source;
    PublishPosition(part, source);
}

unsigned char CarPartCuller::PartVisibility(unsigned index) const {
    const auto address = reinterpret_cast<std::uintptr_t>(this) + (index << 5);
    return reinterpret_cast<const volatile CarPartCuller*>(address)->visibility;
}
}  // namespace nfs::car
