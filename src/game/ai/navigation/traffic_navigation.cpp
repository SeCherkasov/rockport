#include "game/math/transforms/transform.h"
#include "game/math/scalar/near_zero.h"
#include "game/math/transforms/identity_transform.h"
#include "game/math/vectors/vector_constants.h"
#include "game/ai/navigation/traffic_navigation.h"
#include "game/ai/navigation/aiactiontraffic.h"
#include "game/ai/navigation/traffic_action_interfaces.h"
#include "game/world/roads/wroadnav.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { long double UMath_Normalize(float* vector); }
namespace nfs::world {
void NFS_THISCALL WRoadNav_IncNavPosition(void*, float, const float*, float);
void NFS_THISCALL UpdateOccluded_776600(void*, unsigned char);
}

namespace nfs::ai {
namespace {
using Query = void* NFS_THISCALL(void*);
struct DriverTable {
    void* unknown00[18]; Query* navigator;
    void* unknown4c[6]; Query* followed;
};
struct CarrierTable { void* unknown00[8]; Query* position; };
struct __attribute__((may_alias)) FollowedPosition {
    unsigned char unknown00[0x10]; float position[3];
    unsigned char unknown1c[0x10]; volatile unsigned char available;
};
static_assert(offsetof(DriverTable, navigator) == 0x48);
static_assert(offsetof(DriverTable, followed) == 0x64);
static_assert(offsetof(CarrierTable, position) == 0x20);
static_assert(offsetof(FollowedPosition, position) == 0x10);
static_assert(offsetof(FollowedPosition, available) == 0x2c);

using RawWord = unsigned __attribute__((may_alias));
static_assert(sizeof(RawWord) == sizeof(float));
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
unsigned LoadWord(const volatile void* source) {
    return *static_cast<const volatile RawWord*>(source);
}
void StoreWord(volatile void* destination, unsigned word) {
    *static_cast<volatile RawWord*>(destination) = word;
}
void LoadTriple(float* destination, const volatile void* source) {
    const auto* bytes = static_cast<const volatile unsigned char*>(source);
    const unsigned x = LoadWord(bytes);
    const unsigned y = LoadWord(bytes + 4);
    const unsigned z = LoadWord(bytes + 8);
    StoreWord(destination, x);
    StoreWord(destination + 1, y);
    StoreWord(destination + 2, z);
}
void CopyBasis(void* destination, const void* source) {
    auto* out = static_cast<volatile unsigned char*>(destination);
    auto* in = static_cast<const volatile unsigned char*>(source);
    for (unsigned index = 0; index != 16; ++index)
        StoreWord(out + index * 4, LoadWord(in + index * 4));
}
void Difference(float* out, const float* first, const float* second) {
    for (unsigned axis = 0; axis != 3; ++axis) {
        asm volatile("flds %1\n\tfsubs %2\n\tfstps %0"
                     : "=m"(out[axis]) : "m"(first[axis]), "m"(second[axis])
                     : "st", "memory");
    }
}
bool Below(float projected, const volatile float& wanted) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
        : "=a"(status) : "m"(projected), "m"(wanted) : "st", "cc", "memory");
    // Native TEST AH,5 / JP admits only ordered less.
    return ((status >> 8) & 5u) == 1u;
}
bool UsableLength(long double length) {
    unsigned short status;
    asm volatile("fcomps %2\n\tfnstsw %%ax"
        : "=a"(status) : "t"(length), "m"(math::nearZeroThreshold)
        : "st", "cc", "memory");
    return (status & 0x4100u) == 0;
}
} // namespace

struct TrafficNavigation::Scratch {
    float roadPosition[3];
    float carPosition[3];
    float facing[3];
    float separation[3];
    float heading[3];
};

float TrafficNavigation::MeasureProgress(world::WRoadNav& navigator, Scratch& scratch) {
    LoadTriple(scratch.roadPosition, navigator.position);
    void* carrier = action_.navigator;
    auto* standing = static_cast<const float*>(
        traffic::TableOf<CarrierTable>(carrier).position(carrier));
    LoadTriple(scratch.carPosition, standing);
    LoadTriple(scratch.facing, &navigator.field_bc);
    math::NormaliseIntoGated(scratch.facing, scratch.facing);
    Difference(scratch.separation, scratch.roadPosition, scratch.carPosition);
    const long double reach = math::UMath_Normalize(scratch.separation);

    // The default direction is captured before publishing the narrowed projection.
    const unsigned z = LoadWord(&::nfs::math::vectorConstants.zeroVector[2]);
    const unsigned x = LoadWord(&::nfs::math::vectorConstants.zeroVector[0]);
    const unsigned y = LoadWord(&::nfs::math::vectorConstants.zeroVector[1]);
    StoreWord(scratch.heading + 2, z);
    StoreWord(scratch.heading, x);
    StoreWord(scratch.heading + 1, y);
    const long double along =
        (static_cast<long double>(scratch.facing[2]) * scratch.separation[2] +
         static_cast<long double>(scratch.facing[1]) * scratch.separation[1]) +
        static_cast<long double>(scratch.separation[0]) * scratch.facing[0];
    float projected;
    const long double product = along * reach;
    asm volatile("fstps %0" : "=m"(projected) : "t"(product) : "st", "memory");
    return projected;
}

void TrafficNavigation::ChooseHeading(Scratch& scratch) {
    // Normalize can call through shared state: fetch the driver again here.
    void* driver = action_.vehicle;
    auto* followed = static_cast<FollowedPosition*>(
        traffic::TableOf<DriverTable>(driver).followed(driver));
    if (followed == nullptr || followed->available == 0) return;
    float target[3];
    LoadTriple(target, followed->position);
    Difference(scratch.heading, target, scratch.carPosition);
    math::UMath_Normalize(scratch.heading);
}

void TrafficNavigation::Advance(world::WRoadNav& navigator, Scratch& scratch,
                                float projected) {
    // Read the true incoming word after the followed-target callback.
    if (!Below(projected, wanted_)) return;
    unsigned total = LoadWord(&wanted_);
    asm volatile("" : "+r"(total) : : "memory");
    float remaining;
    asm volatile("flds %1\n\tfsubs %2\n\tfstps %0"
        : "=m"(remaining) : "m"(wanted_), "m"(projected) : "st", "memory");
    world::WRoadNav_IncNavPosition(&navigator, remaining, scratch.heading,
                                  __builtin_bit_cast(float, total));
}

void TrafficNavigation::PublishPose(world::WRoadNav& navigator, bool parked) {
    CopyBasis(&action_.field_6c, ::nfs::math::IdentityTransform());
    float axis[3];
    LoadTriple(axis, &navigator.field_bc);
    if (!UsableLength(math::UMath_Normalize(axis))) return;
    float basis[16];
    void* built = math::Matrix4::BuildDirectionFrame(basis, axis, nullptr);
    CopyBasis(&action_.field_6c, built);

    const volatile world::WRoadNav& current = navigator;
    const volatile float* position = current.position;
    if (!parked && current.trailEnabled != 0 &&
        (current.occlusion[0] != nullptr || current.occlusion[1] != nullptr))
        position = current.occludedPosition;
    float selected[3];
    LoadTriple(selected, position);
    StoreWord(&action_.field_9c, LoadWord(selected));
    StoreWord(&action_.field_a0, LoadWord(selected + 1));
    StoreWord(&action_.field_a4, LoadWord(selected + 2));
    StoreWord(&action_.field_a8, 0x3f800000u);
}

void TrafficNavigation::Update() {
    void* driver = action_.vehicle;
    auto& navigator = *static_cast<world::WRoadNav*>(
        traffic::TableOf<DriverTable>(driver).navigator(driver));
    const bool parked = action_.resetCount != 0;
    if (!parked) {
        if (static_cast<volatile world::WRoadNav&>(navigator).field_2c0 == 0) {
            Scratch scratch;
            const float projected = MeasureProgress(navigator, scratch);
            ChooseHeading(scratch);
            Advance(navigator, scratch, projected);
        }
        world::UpdateOccluded_776600(&navigator, 1);
    }
    PublishPose(navigator, parked);
}
} // namespace nfs::ai
