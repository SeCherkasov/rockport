#pragma once

#include "game/attrib/collections/array.h"
#include "game/car/powertrain/powertrain_collection.h"
#include "game/math/calculation.h"
#include <cstddef>
#include <cstdint>

namespace nfs::car {

struct __attribute__((may_alias)) TransmissionRatioTables {
    attrib::Array gearRatios;
    unsigned char unk_08[0x38];
    attrib::Array torqueScales;
};
static_assert(offsetof(TransmissionRatioTables, torqueScales) == 0x40);
static_assert(sizeof(TransmissionRatioTables) == 0x48);

struct PowertrainNudge;
struct InductionBoostInput {
    const PowertrainCollection* engine;
    const PowertrainCollection* induction;
    unsigned rpmBits;
    unsigned spoolBits;
    const PowertrainNudge* tunings;
    float* pressure;
};
struct EngineTuning {
    static math::Calculation Inertia(const PowertrainCollection*, unsigned char driven);
    static math::Calculation Boost(InductionBoostInput);
    static math::Calculation InductionBoostEntry(const PowertrainCollection*, const PowertrainCollection*,
                                                 float, float, const PowertrainNudge*, float*);
    static math::Calculation Torque(const PowertrainCollection*, float rpm);
};
struct TransmissionRatioArray {
    static math::Calculation Read(attrib::Array*, const volatile unsigned& index);
};
math::Calculation DrivetrainSpeedometerRead(const PowertrainCollection*, const PowertrainCollection*,
                                            const PowertrainCollection*, unsigned rpmBits, unsigned gear,
                                            std::uintptr_t unused);

} // namespace nfs::car
