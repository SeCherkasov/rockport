#pragma once

#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#endif
#include "game/car/suspension/suspension_drive_torque.h"
#include "game/car/suspension/suspension_differential.h"
#include "game/attrib/collections/array.h"
#include "game/math/calculation.h"
#include "game/math/scalar/interval.h"
#include "game/math/scalar/tableangle.h"
#include <bit>

namespace nfs::attrib {
unsigned NFS_THISCALL ArrayGetCount(const Array*);
void* DefaultValuePtr(unsigned);
}
namespace nfs::math {
float AbsoluteValue(float);
}
namespace nfs::car::drive_torque {
using Scalar = ChassisStateScalar;
struct __attribute__((may_alias)) Wheel {
    unsigned char unk_00[0x78];
    Scalar compression;
    unsigned char unk_7c[0x54];
    Scalar angularSpeed;
    unsigned char unk_d4[0xc];
    Scalar driveTorque;
    unsigned char unk_e4[8];
    Scalar tractionBoost;
    Scalar slip;
    unsigned char unk_f4[0x3c];
    Scalar sidewaysSpeed;
    volatile unsigned char brakeLocked;
};
struct __attribute__((may_alias)) Attributes {
    unsigned char unk_00[0x2c];
    ::nfs::attrib::Array differential;
    Scalar differentialFactors[3];
    unsigned char unk_40[0x30];
    Scalar torqueSplit;
};
struct AxleContext {
    Differential differential;
    float torque;
    float control[2] = {1.0f, 1.0f};
    float boost[2] = {1.0f, 1.0f};
    float forward;
    float sideways;
    unsigned char locked = 0;
};
using AmountFn = float NFS_THISCALL(void*);
struct __attribute__((may_alias)) TransmissionTable {
    void* unk_00[8];
    AmountFn* volatile driveTorque;
};
// Capture the physical ST0 answer without inserting an F32 return spill.
// The caller separately keeps the native rounded copy when it needs one.
inline math::Calculation RampWide(float value, float high) {
#if defined(__i386__)
    long double answer;
    asm volatile("" : "=t"(answer)
                 : "0"(::nfs::math::InverseLerp_401ae0(value, 1.0f, high))
                 : "memory");
    return answer;
#else
    return ::nfs::math::InverseLerp_401ae0(value, 1.0f, high);
#endif
}
inline float Narrow(math::Calculation value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
#if defined(__i386__)
inline float Zero() { return *reinterpret_cast<volatile const float*>(NFS_AT(sharedFloatZero)); }
inline float One() { return *reinterpret_cast<volatile const float*>(NFS_AT(sharedUnitAndBaseInterface)); }
inline float Half() { return *reinterpret_cast<volatile const float*>(NFS_AT(sharedGeneralHalf)); }
inline float Threshold() { return *reinterpret_cast<volatile const float*>(NFS_AT(sharedVehicleAndMathEpsilon)); }
#else
inline float Zero() { return 0.0f; }
inline float One() { return 1.0f; }
inline float Half() { return 0.5f; }
inline float Threshold() { return 0.000001f; }
#endif
inline float ReadDriveTorque(void* source) {
    auto* const table = *reinterpret_cast<TransmissionTable* volatile*>(source);
    return Narrow(table->driveTorque(source));
}
inline unsigned ReadFactor(Attributes* held, unsigned index) {
    // Reuse the existing GetLength boundary; the captured attributes pointer
    // survives its callback, while the factor data is read afterwards.
#if defined(__i386__)
    const unsigned count = ::nfs::attrib::ArrayGetCount(
        reinterpret_cast<const ::nfs::attrib::Array*>(&held->differential));
#else
    // ArrayGetCount/Array::Count reads this word and has no other effects.
    const unsigned count = held->differential.count;
#endif
    if (index < count) return held->differentialFactors[index].bits;
    const auto* value = static_cast<const volatile unsigned*>(::nfs::attrib::DefaultValuePtr(4u));
    return *value;
}
inline void Split(Differential& differential, unsigned char locked) {
    Differential::CalculateEntry(&differential, locked);
}
static_assert(offsetof(Wheel, compression) == 0x78);
static_assert(offsetof(Wheel, angularSpeed) == 0xd0);
static_assert(offsetof(Wheel, driveTorque) == 0xe0);
static_assert(offsetof(Wheel, tractionBoost) == 0xec);
static_assert(offsetof(Wheel, slip) == 0xf0);
static_assert(offsetof(Wheel, sidewaysSpeed) == 0x130);
static_assert(offsetof(Wheel, brakeLocked) == 0x134);
static_assert(offsetof(Attributes, differential) == 0x2c);
static_assert(offsetof(Attributes, differentialFactors) == 0x34);
static_assert(offsetof(Attributes, torqueSplit) == 0x70);
static_assert(sizeof(Differential) == 0x20);
static_assert(offsetof(Differential, factor) == 0x14);
static_assert(offsetof(Differential, split) == 0x18);
static_assert(offsetof(TransmissionTable, driveTorque) == sizeof(void*) * 8);
}  // namespace nfs::car::drive_torque
