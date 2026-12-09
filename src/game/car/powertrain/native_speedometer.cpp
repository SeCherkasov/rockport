#if defined(__x86_64__)
#include "game/car/powertrain/native_racer.h"
#include "game/attrib/instances/default_value.h"
#include "core/hook.h"
#include <bit>
#include <cstddef>
namespace nfs::car {
namespace {
using math::Calculation;
template <class Real> float Narrow(Real value) {
    volatile float home = value;
    return home;
}
struct __attribute__((may_alias)) TireDimensions {
    unsigned char unk_00[0x28];
    volatile float aspect[2], rim[2];
    unsigned char unk_38[8];
    volatile float section[2];
};
struct __attribute__((may_alias)) SpeedLimits {
    unsigned char unk_00[0x2c];
    attrib::Array limiter;
    volatile float limit, spread;
    unsigned char unk_3c[0x1c];
    volatile float redline, idle;
};
const volatile float* Element(const attrib::Array* array, unsigned index) {
    return index < array->count ? reinterpret_cast<const volatile float*>(array + 1) + index
                                : static_cast<const volatile float*>(attrib::DefaultValuePtr(4));
}
} // namespace
Calculation DrivetrainSpeedometerRead(const PowertrainCollection* transmissionOwner,
                                      const PowertrainCollection* engineOwner,
                                      const PowertrainCollection* tireOwner, unsigned rpm, unsigned gear,
                                      std::uintptr_t) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        auto* ratios = static_cast<const attrib::Array*>(transmissionOwner->base);
        auto* ratio = Element(ratios, gear);
        auto* transmission = static_cast<const RacerTransmissionRecord*>(transmissionOwner->base);
        Real drive = transmission->finalDrive;
        drive *= *ratio;
        auto* initial = reinterpret_cast<const SpeedLimits*>(engineOwner->base);
        const float range = Narrow(Real(initial->redline) - initial->idle);
        if (drive < Real(0))
            drive = -drive;
        float speed = 0.0f;
        if (drive > Real(0) && range > 0.0f) {
            auto* tires = static_cast<const TireDimensions*>(tireOwner->base);
            Real rear = tires->aspect[1];
            auto* engine = reinterpret_cast<const SpeedLimits*>(engineOwner->base);
            rear *= Real(0.01f);
            rear *= tires->section[1];
            rear *= Real(0.002f);
            const Real rearRim = Real(tires->rim[1]) * Real(0.0254f);
            rear += rearRim;
            rear *= Real(0.5f);
            Real front = tires->aspect[0];
            front *= Real(0.01f);
            front *= tires->section[0];
            front *= Real(0.002f);
            const Real frontRim = Real(tires->rim[0]) * Real(0.0254f);
            front += frontRim;
            front *= Real(0.5f);
            Real radius = rear + front;
            radius *= Real(0.5f);
            Real clutch = std::bit_cast<float>(rpm);
            clutch -= engine->idle;
            clutch /= drive;
            clutch /= Real(range);
            clutch *= engine->redline;
            Real value = radius * clutch;
            value *= Real(std::bit_cast<float>(0x3dd67750u));
            speed = Narrow(value);
        }
        auto* limits = reinterpret_cast<const SpeedLimits*>(engineOwner->base);
        const Real limit = Real(*Element(&limits->limiter, 0)) * Real(0.44703f);
        if (!(limit > Real(0)) || Real(speed) < limit)
            return speed;
        return limit;
    });
}
Calculation EngineRacer::CalculateSpeedometer(EngineGearArguments& args) {
    const auto state = simulationOwner->Mode();
    const unsigned gear = args.second, rpm = args.first;
    return DrivetrainSpeedometerRead(&transmissionCollection, &engineCollection, &inductionCollection, rpm,
                                     gear, state);
}
Calculation EngineRacer::ReadSpeedometer() {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        const float wheel = wheelAngularVelocity;
        auto* owner = simulationOwner;
        const Real speed = Real(wheel) * Real(9.549296f);
        auto* table = owner->table;
        const unsigned gear = unsigned(selectedGear);
        const float scaled = Narrow(speed);
        const auto state = table->mode(owner);
        return DrivetrainSpeedometerRead(&transmissionCollection, &engineCollection, &inductionCollection,
                                         std::bit_cast<unsigned>(scaled), gear, state);
    });
}
Calculation EngineRacer::CalculateSpeedometerEntry(void* self, unsigned rpm, unsigned gear) {
    EngineGearArguments args{rpm, gear};
    return static_cast<EngineRacer*>(self)->CalculateSpeedometer(args);
}
Calculation EngineRacer::ReadSpeedometerEntry(void* face) {
    auto* self =
        reinterpret_cast<EngineRacer*>(static_cast<unsigned char*>(face) - offsetof(EngineRacer, gearbox));
    return self->ReadSpeedometer();
}
} // namespace nfs::car
NFS_BIND_CODE(0x0066c610, nfs::car::DrivetrainSpeedometerRead);
NFS_BIND_CODE(0x00692540, nfs::car::EngineRacer::CalculateSpeedometerEntry);
NFS_BIND_CODE(0x00692640, nfs::car::EngineRacer::ReadSpeedometerEntry);
#endif
