#pragma once
#include "game/math/calculation.h"

namespace nfs::frontend {
struct GarageHeatPart {
    void* volatile installedRecord;
    volatile unsigned slot;
    volatile unsigned char stock;
};
struct GarageHeatLink {
    GarageHeatLink* volatile next;
    GarageHeatPart* volatile part;
    volatile unsigned char enabled;
};
// Collection ownership stays with the live attribute database. Each scale
// acquires and releases the default collection, including a missing value.
struct GarageHeatTuning {
    virtual ~GarageHeatTuning() = default;
    virtual void* Acquire(unsigned classKey, unsigned collectionKey) = 0;
    virtual const volatile float* Value(void* handle, unsigned key) = 0;
    virtual void Release(void* handle) = 0;
};
struct GarageHeatRuntime {
    virtual ~GarageHeatRuntime() = default;
    virtual bool HasCar() = 0;
    virtual const volatile float* CareerHeat() = 0;
    virtual void* Installed(unsigned slot) = 0;
    virtual bool Pending() = 0;
    virtual unsigned char CareerFlags() = 0;
    virtual unsigned char AllowHeat() = 0;
    virtual unsigned char BackRoom() = 0;
};
struct GarageHeatRating {
    GarageHeatRuntime& runtime;
    GarageHeatTuning& tuning;
    GarageHeatLink& installed;
    math::Calculation Actual();
    math::Calculation Current();
    math::Calculation With(GarageHeatPart* replacement);
    void Apply(GarageHeatPart*, volatile float& heat);
private:
    void ApplyInstalled(GarageHeatPart*, volatile float&);
};
} // namespace nfs::frontend
