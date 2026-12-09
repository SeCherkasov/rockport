#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/ai/navigation/traffic_driving_update.h"
#include "game/ai/navigation/aiactiontraffic.h"
#include "game/ai/navigation/traffic_action_interfaces.h"
#include "game/ai/navigation/traffic_navigation.h"
#include "game/math/legacy/rawmath.h"
#include "game/world/roads/wroadnav.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::math {
float InverseLerp_401ae0(float value, float low, float high);
long double UMath_Normalize(float* vector);
}
namespace nfs::ai {
// Existing 411820 contract: ECX action, two F32 words, RET8, F32 result in ST0.
float NFS_THISCALL AIActionTraffic_ComputeSpeed(void*, float, float);

namespace {
constexpr float carriedMotionScale = 20.0f;

using Query = void* NFS_THISCALL(void*);
using Scalar = long double NFS_THISCALL(void*);
using SetScalar = void NFS_THISCALL(void*, float);
using SetMode = void NFS_THISCALL(void*, int);
using SetPose = void NFS_THISCALL(void*, float*);

struct VehicleTable {
    void* unknown00[11]; SetMode* trafficMode;
    void* unknown30[2]; SetScalar* speed; SetPose* pose;
    void* unknown40[2]; Query* navigator;
    void* unknown4c; SetMode* avoidance; void* unknown54[7]; SetScalar* advance;
};
struct MoverTable {
    void* unknown00[5]; Scalar* drift;
    void* unknown18[2]; Query* position;
    void* unknown24[2]; Scalar* speed;
};
struct ControlsTable {
    void* unknown00[5]; SetScalar* throttle; SetScalar* brake;
    SetScalar* handbrake; void* unknown20; SetScalar* steering;
};
static_assert(offsetof(VehicleTable, trafficMode) == 0x2c);
static_assert(offsetof(VehicleTable, speed) == 0x38);
static_assert(offsetof(VehicleTable, pose) == 0x3c);
static_assert(offsetof(VehicleTable, navigator) == 0x48);
static_assert(offsetof(VehicleTable, avoidance) == 0x50);
static_assert(offsetof(VehicleTable, advance) == 0x70);
static_assert(offsetof(MoverTable, drift) == 0x14);
static_assert(offsetof(MoverTable, position) == 0x20);
static_assert(offsetof(MoverTable, speed) == 0x2c);
static_assert(offsetof(ControlsTable, throttle) == 0x14);
static_assert(offsetof(ControlsTable, brake) == 0x18);
static_assert(offsetof(ControlsTable, handbrake) == 0x1c);
static_assert(offsetof(ControlsTable, steering) == 0x24);

template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using RawWord = unsigned __attribute__((may_alias));
static_assert(sizeof(RawWord) == sizeof(float));
unsigned LoadWord(const volatile void* address) {
    return *static_cast<const volatile RawWord*>(address);
}
void StoreWord(volatile void* address, unsigned word) {
    *static_cast<volatile RawWord*>(address) = word;
}
float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}

// Read the three differences before publishing any result. Native narrows Z,
// then X, then Y; these stores use the caller's x87 rounding control.
void MeasureSeparation(float* apart, const float* point, world::WRoadNav& navigator) {
    float x, y, z;
    asm volatile("flds %3\n\tfsubs %6\n\tflds %4\n\tfsubs %7\n\t"
        "flds %5\n\tfsubs %8\n\tfstps %2\n\tfxch %%st(1)\n\t"
        "fstps %0\n\tfstps %1"
        : "=m"(x), "=m"(y), "=m"(z)
        : "m"(point[0]), "m"(point[1]), "m"(point[2]),
          "m"(navigator.position[0]), "m"(navigator.position[1]), "m"(navigator.position[2])
        : "st", "st(1)", "st(2)", "memory");
    StoreWord(apart, LoadWord(&x));
    StoreWord(apart + 1, LoadWord(&y));
    StoreWord(apart + 2, LoadWord(&z));
}
bool DirectionRecovered(long double threshold, long double alignment) {
    unsigned short status;
    asm volatile("fcompp\n\tfnstsw %%ax" : "=a"(status)
        : "t"(threshold), "u"(alignment) : "st", "st(1)", "cc", "memory");
    // TEST AH,5 / JP: ordered less only; unordered does not change the state.
    return (status & 0x0500u) == 0x0100u;
}
bool AdvanceAccidentTimer(volatile float& timer) {
    unsigned short status;
    asm volatile("flds %1\n\tfsubs %2\n\tfsts %1\n\tfcomps %3\n\tfnstsw %%ax"
        : "=a"(status), "+m"(timer)
        : "m"(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))),
          "m"(Global<const float>(NFS_AT(sharedFloatZero)))
        : "st", "cc", "memory");
    // The published timer is F32, but the comparison uses the wide subtraction.
    return (status & 0x4100u) == 0x0100u || (status & 0x4100u) == 0x4000u;
}
} // namespace

struct TrafficDrivingUpdate::Motion {
    world::WRoadNav* navigator;
    void* mover;
    float paced;
    float step;
    float carried;
    int recovery;
};

void TrafficDrivingUpdate::MeasureMotion(Motion& motion) {
    void* vehicle = action_.vehicle;
    motion.navigator = static_cast<world::WRoadNav*>(
        traffic::TableOf<VehicleTable>(vehicle).navigator(vehicle));
    void* owner = action_.owner;
    motion.mover = traffic::TableOf<traffic::OwnerTable>(owner).navigator(owner);
    motion.paced = Narrow(traffic::TableOf<MoverTable>(motion.mover).speed(motion.mover));
    motion.carried = Narrow(math::InverseLerp_401ae0(motion.paced, 0.0f, 25.0f));

    volatile world::WRoadNav& navigator = *motion.navigator;
    if (navigator.trailEnabled != 0 && navigator.occlusion[1] != nullptr)
        StoreWord(&motion.carried, 0x3f800000u);

    // First actual elapsed read; ComputeSpeed captures it again after callbacks.
    motion.step = Narrow(static_cast<long double>(motion.paced) * elapsed_);
    const long double drift = traffic::TableOf<MoverTable>(motion.mover).drift(motion.mover);
    motion.recovery = action_.resetCount;
    motion.carried = Narrow(drift +
        ((static_cast<long double>(motion.carried) *
          carriedMotionScale +
          Global<const float>(NFS_AT(earlySharedFloatTen))) + motion.step));
}

void TrafficDrivingUpdate::RecoverDirection(Motion& motion) {
    if (motion.recovery == 0) {
        traffic::TableOf<MoverTable>(motion.mover).position(motion.mover);
    } else if (motion.recovery == 1) {
        float facing[3], apart[3];
        math::NormaliseIntoGated(&motion.navigator->field_bc, facing);
        auto* point = static_cast<const float*>(
            traffic::TableOf<MoverTable>(motion.mover).position(motion.mover));
        MeasureSeparation(apart, point, *motion.navigator);
        math::UMath_Normalize(apart);
        const long double alignment =
            (static_cast<long double>(facing[2]) * apart[2] +
             static_cast<long double>(facing[1]) * apart[1]) +
             static_cast<long double>(apart[0]) * facing[0];
        const long double threshold = -static_cast<long double>(motion.step) *
            Global<const float>(NFS_AT(earlySharedFloatHalf));
        if (DirectionRecovered(threshold, alignment)) action_.resetCount = 2;
    } else if (motion.recovery == 2) {
        traffic::TableOf<MoverTable>(motion.mover).position(motion.mover);
        void* vehicle = action_.vehicle;
        asm volatile("" : "+r"(vehicle) : : "memory");
        action_.resetCount = 0;
        traffic::TableOf<VehicleTable>(vehicle).avoidance(vehicle, 1);
    }
}

void TrafficDrivingUpdate::PublishMovement(Motion& motion) {
    // Hold the original raw carried word across the navigation callback.
    unsigned carried = LoadWord(&motion.carried);
    asm volatile("" : "+r"(carried) : : "memory");
    UpdateTrafficNavigation(&action_, __builtin_bit_cast(float, carried));
    void* vehicle = action_.vehicle;
    traffic::TableOf<VehicleTable>(vehicle).advance(vehicle, __builtin_bit_cast(float, carried));
    const float speed = AIActionTraffic_ComputeSpeed(&action_, motion.paced, elapsed_);
    // 411E90 overwrites the caller's elapsed word before the navigator flag read.
    asm volatile("fstps %0" : "=m"(elapsed_) : "t"(speed) : "st", "memory");

    const bool driving = static_cast<volatile world::WRoadNav*>(motion.navigator)->field_50 != 0;
    vehicle = action_.vehicle;
    const VehicleTable* table = &traffic::TableOf<VehicleTable>(vehicle);
    if (driving) {
        table->pose(vehicle, &action_.field_9c);
        vehicle = action_.vehicle;
        table = &traffic::TableOf<VehicleTable>(vehicle);
        // Pose may change the actual word: native reloads it after that callback.
        table->speed(vehicle, __builtin_bit_cast(float, LoadWord(&elapsed_)));
    } else {
        table->speed(vehicle, 0.0f);
    }
}

void TrafficDrivingUpdate::UpdateAccidentControls() {
    const int state = action_.accidentState;
    if (state == 1) {
        if (AdvanceAccidentTimer(action_.accidentTimer)) {
            action_.accidentState = 2;
            StoreWord(&action_.accidentTimer, 0);
        }
        void* controls = action_.controller;
        if (controls == nullptr) return;
        traffic::TableOf<ControlsTable>(controls).brake(controls, 0.0f);
        controls = action_.controller;
        traffic::TableOf<ControlsTable>(controls).handbrake(controls, 0.0f);
        controls = action_.controller;
        traffic::TableOf<ControlsTable>(controls).steering(controls, 0.0f);
        if (action_.specialDriver != 0) return;
        controls = action_.controller;
        traffic::TableOf<ControlsTable>(controls).throttle(controls, 1.0f);
    } else if (state == 2) {
        void* controls = action_.controller;
        if (controls == nullptr) return;
        traffic::TableOf<ControlsTable>(controls).brake(controls, 0.0f);
        controls = action_.controller;
        traffic::TableOf<ControlsTable>(controls).handbrake(controls, 1.0f);
        if (action_.specialDriver != 0) return;
        controls = action_.controller;
        traffic::TableOf<ControlsTable>(controls).throttle(controls, 1.0f);
    } else {
        void* vehicle = action_.vehicle;
        traffic::TableOf<VehicleTable>(vehicle).trafficMode(vehicle, 3);
    }
}

void TrafficDrivingUpdate::Update() {
    Motion motion;
    MeasureMotion(motion);
    RecoverDirection(motion);
    PublishMovement(motion);
    UpdateAccidentControls();
}
} // namespace nfs::ai
