#if defined(__x86_64__)
#include "game/car/powertrain/drivetrain_shift_points.h"
#include "game/car/powertrain/native_spline.h"
#include "game/attrib/instances/default_value.h"
#include "core/hook.h"
#include <bit>

namespace nfs::car {
namespace {
template<class Real> float Narrow(Real value) {
    volatile float result = value;
    return result;
}
const volatile float* Element(const PowertrainCollection* collection, unsigned index) {
    const auto* array = static_cast<const attrib::Array*>(collection->base);
    return index < array->count ? reinterpret_cast<const volatile float*>(array + 1) + index
                               : static_cast<const volatile float*>(attrib::DefaultValuePtr(4));
}
struct __attribute__((may_alias)) Limits {
    unsigned char unk_00[0x58];
    volatile float redline, idle;
};
template<class Real> bool HasRatio(float ratio) {
    const Real absolute = ratio < 0.0f ? -Real(ratio) : Real(ratio);
    return absolute > Real(std::bit_cast<float>(0x3727c5acu));
}
} // namespace

unsigned DrivetrainShiftPoints::Compute(void* transmissionValue, void* engineValue,
                                       void* inductionValue, float* primary,
                                       float* secondary, unsigned capacity) {
    auto* transmission = static_cast<PowertrainCollection*>(transmissionValue);
    auto* engine = static_cast<PowertrainCollection*>(engineValue);
    auto* induction = static_cast<PowertrainCollection*>(inductionValue);
    return math::WithPrecision([&]<class Real>() -> unsigned {
        for (unsigned i = 0; i != capacity; ++i) {
            primary[i] = 0.0f;
            secondary[i] = 0.0f;
        }
        const unsigned entries = static_cast<const attrib::Array*>(transmission->base)->count;
        if (capacity < entries) return entries & 0xffffff00u;
        const float far = static_cast<const Limits*>(engine->base)->redline;
        const int limit = static_cast<int>(entries) - 1;
        for (int index = 2; index < limit; ++index) {
            const float ratio = *Element(transmission, unsigned(index));
            const float next = *Element(transmission, unsigned(index + 1));
            Real walked = (Real(far) + static_cast<const Limits*>(engine->base)->idle) * Real(0.5f);
            float position = Narrow(walked);
            bool found = false;
            while (walked < Real(far)) {
                const unsigned at = std::bit_cast<unsigned>(position);
                // Preserve the actual 673529 outgoing operand order: RPM=1,
                // spool=position. This differs from the rating sampler.
                const float raised = Narrow(Real(EngineTuning::Boost(
                    {engine, induction, 0x3f800000u, at, nullptr, nullptr})) + Real(1));
                const float reference = Narrow(Real(EngineTuning::Torque(engine, position)) * raised);
                Real reached = Real(0);
                if (HasRatio<Real>(ratio)) {
                    Real reciprocal = Real(1) / ratio;
                    const float storedReciprocal = Narrow(reciprocal);
                    reciprocal *= next;
                    const float mapped = Narrow(reciprocal * position);
                    const float raisedMapped = Narrow(Real(EngineTuning::Boost(
                        {engine, induction, 0x3f800000u, std::bit_cast<unsigned>(mapped), nullptr, nullptr})) + Real(1));
                    reached = Real(EngineTuning::Torque(engine, mapped)) * raisedMapped;
                    reached *= storedReciprocal;
                    reached *= next;
                }
                if (reached >= Real(reference)) {
                    primary[index] = position;
                    found = true;
                    break;
                }
                walked = Real(position) + Real(50);
                position = Narrow(walked);
            }
            if (!found) primary[index] = Narrow(Real(far) - Real(100));
            secondary[index + 1] = HasRatio<Real>(ratio)
                ? Narrow((Real(next) / ratio) * primary[index]) : 0.0f;
        }
        primary[unsigned(limit)] = static_cast<const Limits*>(engine->base)->redline;
        return (unsigned(limit) & 0xffffff00u) | 1u;
    });
}
unsigned EngineSpline::ResolveShiftPoints() {
    return DrivetrainShiftPoints::Compute(&transmissionCollection, &engineCollection,
                                         &nosCollection, downshiftRpm, upshiftRpm, 10);
}
unsigned EngineSpline::ResetShifting() {
    angularRpm = 0.0f;
    shiftHold = 0.0f;
    simulationOutput = 0.0f;
    unk_6c = 2;
    selectedGear = 2;
    return ResolveShiftPoints();
}
unsigned EngineSpline::ResolveShiftPointsEntry(EngineSpline* self) { return self->ResolveShiftPoints(); }
unsigned EngineSpline::ResetShiftingEntry(EngineSpline* self) { return self->ResetShifting(); }
} // namespace nfs::car
NFS_BIND_CODE(0x00673400, nfs::car::DrivetrainShiftPoints::Compute);
NFS_BIND_CODE(0x00693280, nfs::car::EngineSpline::ResolveShiftPointsEntry);
NFS_BIND_CODE(0x006a1430, nfs::car::EngineSpline::ResetShiftingEntry);
#endif
