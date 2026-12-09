#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/original_data/shared/unit_conversion_data.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/car/powertrain/drivetrain_shift_points.h"
#include <bit>
#include "game/car/powertrain/engine_drivetrain.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {
using DefaultValuePtrFn = void*(unsigned);;
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
float PeakSampleAndCursor_66c3a0(void* source, float* cursor);
long double Physics_Info_Torque(void* holder, float at);
long double TireRadius_66bf20(void* instance, unsigned char front);
}  // namespace nfs::attrib
namespace nfs::car {
long double UpgradeFraction_677f80(void* instance, int kind);
unsigned Extra_66c8a0(void* instance);
}  // namespace nfs::car



// The performance figures of a car's attribute instance, zPhysics.obj:
// a fixed-step launch simulation through the gears (callers PerfLevel's
// 0x006794B0 in car/perflevel.cpp, 0x00679580 and 0x00683EB0).

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

// Constants of 0x00678CE0, all read from .rdata by the original.
constexpr auto kHalf = NFS_DATA_LOCATION(sharedGeneralHalf);         // 0.5f
constexpr auto kRpmToRad = NFS_DATA_LOCATION(sharedRpmToRadiansPerSecond);     // 0.10471976f
constexpr auto kMphToMetres = NFS_DATA_LOCATION(sharedMetresPerSecondPerMilePerHour);  // 0.44703f
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);         // 0.0f
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);          // 1.0f
constexpr auto kRadToRpm = NFS_DATA_LOCATION(rdata_008A9394);     // 9.549296f
constexpr auto kFootPounds = NFS_DATA_LOCATION(sharedFootPoundsToNewtonMetres);   // 1.3558f
constexpr auto kNosFloor = NFS_DATA_LOCATION(earlySharedFloatFive);     // 5.0f
constexpr auto kHundredMph = NFS_DATA_LOCATION(rdata_008A9A74);   // 44.703f
constexpr auto kTimeLimit = NFS_DATA_LOCATION(sharedFloat120);    // 120.0f
constexpr auto kEpsilon = NFS_DATA_LOCATION(sharedAttributeAndVehicleEpsilon);      // 1e-6f
// The performance column of the first seven records.
constexpr auto kWeights = NFS_DATA_LOCATION(carUpgradeWeights,
    __builtin_offsetof(::nfs::copy::CarUpgradeWeights, rows[0].performanceWeight));
constexpr auto kWeightsEnd = NFS_DATA_LOCATION(carUpgradeWeights,
    __builtin_offsetof(::nfs::copy::CarUpgradeWeights, rows[7].performanceWeight));

// 0x006269B0, Attrib::DefaultDataArea: cdecl, one word.
using Default678ce0Fn = const void*(unsigned size);
// 0x004AB2C0, 0x0066B970, 0x004AB5D0, 0x00407490, 0x00407510, 0x0066BA60,
// 0x00407630: the Attrib::Gen binders, thiscall, `ret 0xC`.
using Bind678ce0Fn = void* NFS_THISCALL(void* self, const void* source,
                                        unsigned unknown_0c,
                                        void* unknown_00);
// 0x0045A430, Attrib::Instance::~Instance: thiscall, `ret`.
// 0x0066C3A0: cdecl, two words, a float in st(0) the original drops.
using Peak678ce0Fn = float(void* engine, float* cursor);
// 0x0066BF20, tire radius: cdecl, two words, wide answer.
using Radius678ce0Fn = long double(void* instance, unsigned char front);
// 0x0066C8A0: cdecl, one word, the gear count in eax.
using Gears678ce0Fn = unsigned(void* instance);
// 0x00672FE0, torque at an rpm: cdecl, two words, wide answer.
using Torque678ce0Fn = long double(void* engine, float rpm);
// 0x0066BCC0, induction boost: cdecl, six words, wide answer.
// 0x00677F80, upgrade fraction: cdecl, two words, wide answer.
using Fraction678ce0Fn = long double(void* instance, int kind);

// Bind one Attrib::Gen local from the instance's attribute `key` (12
// default bytes when missing), 0x00678D14..0x00678E5D.
__attribute__((always_inline)) inline void Bind_678ce0(void* local,
                                                       void* instance,
                                                       unsigned key,
                                                       unsigned binder) {
    const void* source =
        ::nfs::attrib::GetValuePtr(instance, key, 0u);
    if (source == nullptr) {
        source = ::nfs::Named<::nfs::attrib::DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(0xcu);
    }
    ::nfs::CodeAt<Bind678ce0Fn>(binder)(local, source, 0u, nullptr);
}

// Release the seven locals in the original's order (0x00679374..0x006793F8
// and 0x00679404..0x00679488).
__attribute__((always_inline)) inline void Release_678ce0(
    void* a, void* b, void* c, void* d, void* e, void* f, void* g) {
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(a));
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(b));
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(c));
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(d));
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(e));
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(f));
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(g));
}

}  // namespace

// 0x00678CE0, 1993 bytes. Fills the three floats at `self` (+0 time to
// 44.703 m/s, +4 top speed, +8 a rating blended between the two values of
// attribute 0xAACBE2E7 by upgrade weights) from the instance `instance`,
// simulating a launch in steps of 1.0 (0.125 when `pairs` is null) for at
// most 120 units of time. `pairs` gets (speed, acceleration) per step, at
// most `*count` of them (the stored count goes back through `count`).
// Answers in al whether both +0 and +4 came out positive. The seven
// Attrib::Gen locals sit at F+0x58..F+0xD0 (F = esp after `push esi`) and
// are released in reverse. thiscall, `ret 0xC`.
bool NFS_THISCALL Fetch_678ce0(float* self, void* instance, float* pairs,
                               int* count) {
    self[0] = 0.0f;
    self[1] = 0.0f;
    self[2] = 0.0f;

    // 0x00678D14..0x00678E62: bind the seven instances.
    alignas(4) unsigned char engine[0x14];
    alignas(4) unsigned char induction[0x14];
    alignas(4) unsigned char transmission[0x14];
    alignas(4) unsigned char chassis[0x14];
    alignas(4) unsigned char tires[0x14];
    alignas(4) unsigned char other[0x14];
    alignas(4) unsigned char nos[0x14];
    Bind_678ce0(engine, instance, 0xf1f5fbc7u, CodeAddress(0x004ab2c0u));
    Bind_678ce0(induction, instance, 0xc92a0142u, CodeAddress(0x0066b970u));
    Bind_678ce0(transmission, instance, 0x07a7a3e5u, CodeAddress(0x004ab5d0u));
    Bind_678ce0(chassis, instance, 0xafa210f0u, CodeAddress(0x00407490u));
    Bind_678ce0(tires, instance, 0xbd38d1cau, CodeAddress(0x00407510u));
    Bind_678ce0(other, instance, 0x36350867u, CodeAddress(0x0066ba60u));
    Bind_678ce0(nos, instance, 0xb1669f64u, CodeAddress(0x00407630u));

    // 0x00678E62..0x00678F26: engine figures and the shift points.
    float peak;  // F+0x44
    ::nfs::Named<Peak678ce0Fn>(&::nfs::attrib::PeakSampleAndCursor_66c3a0)(engine, &peak);
    volatile float radius =  // F+0xC
        ::nfs::Named<Radius678ce0Fn>(&::nfs::attrib::TireRadius_66bf20)(instance, 0) *
        Global<const float>(NFS_LOCATION_ADDRESS(kHalf));
    const float drive = At<float>(At<void*>(transmission, 0x8), 0x80);
    unsigned char* const layout = At<unsigned char*>(engine, 0x8);
    const float idle = At<float>(layout, 0x5c);  // F+0x34
    const float red = At<float>(layout, 0x58);   // F+0x24
    volatile float idleRad = Wide(idle) * Global<const float>(NFS_LOCATION_ADDRESS(kRpmToRad));
    volatile float redRad = Wide(red) * Global<const float>(NFS_LOCATION_ADDRESS(kRpmToRad));
    const float* topSource =
        ::nfs::attrib::ArrayGetCount(reinterpret_cast<const ::nfs::attrib::Array*>(layout + 0x2c)) > 0u
            ? reinterpret_cast<const float*>(layout + 0x34)
            : static_cast<const float*>(
                  ::nfs::Named<::nfs::attrib::DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(4u));
    volatile float top = Wide(*topSource) *  // F+0x2C
                         Global<const float>(NFS_LOCATION_ADDRESS(kMphToMetres));
    float shifts[24];  // F+0xE4, 12 + 12 words
    if ((DrivetrainShiftPoints::Compute(
            transmission, engine, induction, shifts, shifts + 12, 12u) & 0xffu) == 0) {
        goto fail;
    }
    if (radius <= Global<const float>(NFS_LOCATION_ADDRESS(kZero))) {
        goto fail;
    }
    if (drive <= Global<const float>(NFS_LOCATION_ADDRESS(kZero))) {
        goto fail;
    }

    {
        // 0x00678F58..0x00678FE1: the state of the run.
        const float mass = At<float>(At<void*>(instance, 0x8), 0x38);
        int stored = 0;     // F+0x38
        float dt = 1.0f;    // F+0x20
        if (pairs == nullptr) {
            dt = 0.125f;
        }
        int capacity = 0;  // F+0x48
        if (count != nullptr) {
            capacity = *count;
        }
        const unsigned last =  // F+0x1C
            ::nfs::Named<Gears678ce0Fn>(&::nfs::car::Extra_66c8a0)(instance) - 1u;
        volatile float slope = (Wide(redRad) - idleRad) / redRad;  // F+0x54
        volatile float perRadius = Wide(Global<const float>(NFS_LOCATION_ADDRESS(kOne))) / radius;
        volatile float perMass = Wide(Global<const float>(NFS_LOCATION_ADDRESS(kOne))) / mass;
        const float idleRadius = idleRad;  // F+0x50

        volatile float timeSlot = 0.0f;   // F+0x10
        volatile float speedSlot = 0.0f;  // F+0x14
        volatile float rpmSlot;    // F+0xC
        volatile float ratio;      // F+0x18, then the acceleration
        unsigned gear = 0;         // ebx
        // A volatile copy: a plain pointer lets GCC unswitch the loop into
        // two copies of every call.
        float* volatile pairsSlot = pairs;
        for (;;) {
            // 0x00678FE1..0x0067904B: engine speed in this gear, clamped.
            void* const gears = At<void*>(transmission, 0x8);
            const float* factor =
                gear + 2u < ::nfs::attrib::ArrayGetCount(
                    reinterpret_cast<const ::nfs::attrib::Array*>(gears))
                    ? reinterpret_cast<const float*>(
                          static_cast<unsigned char*>(gears) + 0x8 +
                          (gear + 2u) * 4u)
                    : static_cast<const float*>(
                          ::nfs::Named<::nfs::attrib::DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(4u));
            ratio = Wide(drive) * *factor;
            long double rpm =
                ((Wide(perRadius) * speedSlot * ratio) * slope + idleRadius) *
                Global<const float>(NFS_LOCATION_ADDRESS(kRadToRpm));
            if (!(rpm < red)) {
                rpm = red;
            }
            if (idle > rpm) {
                rpm = idle;
            }
            rpmSlot = rpm;
            if (gear == 0u) {
                if (!(rpm > peak)) {
                    rpm = peak;
                }
                rpmSlot = rpm;
            }

            // 0x0067906C..0x00679102: wheel force over mass.
            const float at = rpmSlot;
            volatile float torque =  // F+0x30
                ::nfs::Named<Torque678ce0Fn>(&::nfs::attrib::Physics_Info_Torque)(engine, at);
            const long double boost =
                ::nfs::car::EngineTuning::Boost({
                    reinterpret_cast<unsigned>(engine), reinterpret_cast<unsigned>(induction),
                    std::bit_cast<unsigned>(at), 0x3f800000u, 0, 0});
            long double force = (boost + Global<const float>(NFS_LOCATION_ADDRESS(kOne))) *
                                (Wide(torque) *
                                 Global<const float>(NFS_LOCATION_ADDRESS(kFootPounds)));
            force = force * ratio;
            void* const bottle = At<void*>(nos, 0x8);
            const float limit = At<float>(bottle, 0x10);
            if (timeSlot < limit &&
                speedSlot > Global<const float>(NFS_LOCATION_ADDRESS(kNosFloor))) {
                force = force * (Wide(At<float>(bottle, 0x4)) +
                                 Global<const float>(NFS_LOCATION_ADDRESS(kOne)));
            }
            force = force * perRadius;
            ratio = Wide(perMass) * force;

            // 0x00679102..0x00679126: record the step.
            float* const steps = pairsSlot;  // the original rereads it
            if (steps != nullptr) {
                int index = capacity;
                if (!(capacity < stored)) {
                    index = stored;
                }
                ++stored;
                steps[index * 2] = speedSlot;
                steps[index * 2 + 1] = ratio;
            }

            // 0x00679126..0x00679191: drag and the new speed.
            long double drag = Wide(At<float>(At<void*>(chassis, 0x8), 0x70)) *
                               speedSlot * speedSlot;
            if (drag < Global<const float>(NFS_LOCATION_ADDRESS(kZero))) {
                drag = -drag;
            }
            drag = drag * perMass;
            const long double next =
                Wide(ratio) * dt + speedSlot - drag * dt;
            speedSlot = next;
            if (next >= Global<const float>(NFS_LOCATION_ADDRESS(kHundredMph))) {
                if (self[0] <= Global<const float>(NFS_LOCATION_ADDRESS(kZero))) {
                    self[0] = timeSlot;
                    dt = 1.0f;
                }
            }

            // 0x00679191..0x006791C4 and 0x00679328..0x0067936D.
            if (top > Global<const float>(NFS_LOCATION_ADDRESS(kZero)) && speedSlot >= top) {
                self[1] = top;
            } else if (gear == last) {
                if (drag > ratio || rpmSlot >= red) {
                    if (self[1] <= Global<const float>(NFS_LOCATION_ADDRESS(kZero))) {
                        self[1] = speedSlot;
                    }
                }
            }

            // 0x006791C6..0x0067921F: advance the clock, shift up.
            timeSlot = Wide(dt) + timeSlot;
            if (self[1] > Global<const float>(NFS_LOCATION_ADDRESS(kZero)) &&
                self[0] > Global<const float>(NFS_LOCATION_ADDRESS(kZero))) {
                break;
            }
            if (rpmSlot >= shifts[gear + 2u]) {
                ++gear;
                if (!(gear < last)) {
                    gear = last;
                }
            }
            if (!(timeSlot < Global<const float>(NFS_LOCATION_ADDRESS(kTimeLimit)))) {
                break;
            }
        }

        // 0x0067921F..0x0067923A.
        if (gear == last || self[1] <= Global<const float>(NFS_LOCATION_ADDRESS(kZero))) {
            self[1] = speedSlot;
        }

        // 0x0067923A..0x006792FD: the rating, weighted by upgrade level.
        const void* low = ::nfs::attrib::GetValuePtr(
            instance, 0xaacbe2e7u, 0u);
        if (low == nullptr) {
            low = ::nfs::Named<::nfs::attrib::DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(4u);
        }
        const float from = *static_cast<const float*>(low);  // F+0x1C
        const void* high = ::nfs::attrib::GetValuePtr(
            instance, 0xaacbe2e7u, 1u);
        if (high == nullptr) {
            high = ::nfs::Named<::nfs::attrib::DefaultValuePtrFn>(&::nfs::attrib::DefaultValuePtr)(4u);
        }
        const float to = *static_cast<const float*>(high);  // F+0x30
        volatile float total = 0.0f;   // F+0x10
        volatile float weights = 0.0f; // F+0xC
        const float* entry = ::nfs::OpaqueAt<const float>(NFS_LOCATION_ADDRESS(kWeights));
        const float* const end = ::nfs::OpaqueAt<const float>(NFS_LOCATION_ADDRESS(kWeightsEnd));
        int kind = 0;
        do {
            weights = Wide(weights) + *entry;
            total = ::nfs::Named<Fraction678ce0Fn>(&::nfs::car::UpgradeFraction_677f80)(instance,
                                                                 kind) *
                        *entry +
                    total;
            entry += 3;
            ++kind;
        } while (entry < end);
        if (weights > Global<const float>(NFS_LOCATION_ADDRESS(kEpsilon))) {
            total = Wide(total) / weights;
        }
        self[2] = (Wide(to) - from) * total + from;
        if (count != nullptr) {
            *count = stored;
        }
        const bool done = self[1] > Global<const float>(NFS_LOCATION_ADDRESS(kZero)) &&
                          self[0] > Global<const float>(NFS_LOCATION_ADDRESS(kZero));
        Release_678ce0(nos, other, tires, chassis, transmission, induction,
                       engine);
        return done;
    }

fail:
    Release_678ce0(nos, other, tires, chassis, transmission, induction,
                   engine);
    return false;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00678ce0, nfs::car::Fetch_678ce0);
NFS_DIAGNOSTIC_CODE(0x00678ce0, nfs::car::Fetch_678ce0);
