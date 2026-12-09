#pragma once

#include "game/ai/steering/capsule_avoidance_steering.h"
#include "core/original.h"
#include <cstddef>
#include <cstdint>
#include <bit>

namespace nfs::ai::capsule_avoidance {

using Slot = std::uintptr_t;
using VehicleTable = CapsuleVehicleTable;
using Vehicle = CapsuleVehicle;
struct __attribute__((may_alias)) BuildArguments {
    volatile Slot vehicleOrWidth;
    volatile Slot from;
    volatile Slot to;
    volatile Slot radius;
};
struct __attribute__((may_alias)) PushArguments {
    volatile Slot steer;
    volatile Slot firstFrom;
    volatile Slot firstTo;
    volatile Slot firstRadiusOrSquaredSum;
    volatile Slot secondFrom;
    volatile Slot secondTo;
    volatile Slot secondRadius;
};
struct __attribute__((may_alias)) PredictionArguments {
    volatile Slot steerOrApartY;
    volatile Slot firstOrRadiusOrStep;
    volatile Slot secondOrLimit;
    volatile Slot baseOrLength;
    volatile Slot weight;
};
#if !defined(__x86_64__)
static_assert(offsetof(VehicleTable, basis) == 4);
static_assert(offsetof(VehicleTable, motion) == 8);
static_assert(offsetof(VehicleTable, extent) == 0x10);
static_assert(sizeof(BuildArguments) == 16);
static_assert(sizeof(PushArguments) == 28);
static_assert(offsetof(PushArguments, firstRadiusOrSquaredSum) == 12);
static_assert(sizeof(PredictionArguments) == 20);
static_assert(offsetof(PredictionArguments, secondOrLimit) == 8);

#endif

using Word = unsigned __attribute__((may_alias));
using FloatWord = float __attribute__((may_alias));
inline unsigned ReadWord(const void* p) {
    return *static_cast<const volatile Word*>(p);
}
inline void WriteWord(void* p, unsigned word) {
    *static_cast<volatile Word*>(p) = word;
}
inline float ReadFloat(const volatile Slot& word) {
    return *reinterpret_cast<const volatile FloatWord*>(&word);
}
template<class Real> inline void RoundToWord(volatile Slot& word, Real value) {
    #if defined(__x86_64__)
    *reinterpret_cast<volatile Word*>(&word) = std::bit_cast<unsigned>(static_cast<float>(value));
    #else
    asm volatile("fstps %0" : "=m"(word) : "t"(value) : "st", "memory");
    #endif
}
template<class Real> inline void RoundToFloat(float& destination, Real value) {
    #if defined(__x86_64__)
    destination = static_cast<float>(value);
    #else
    asm volatile("fstps %0" : "=m"(destination) : "t"(value) : "st", "memory");
    #endif
}
inline void CopyPoint(float* destination, const float* source) {
    const unsigned x = ReadWord(source);
    const unsigned y = ReadWord(source + 1);
    const unsigned z = ReadWord(source + 2);
    WriteWord(destination, x);
    WriteWord(destination + 1, y);
    WriteWord(destination + 2, z);
}
template<class T> T* Pointer(Slot word) { return reinterpret_cast<T*>(word); }
template<class Real> inline bool Greater(Real a, float b) {
    #if defined(__x86_64__)
    return a > static_cast<Real>(b);
    #else
    unsigned short status;
    asm volatile("fcomps %2\n\tfnstsw %%ax"
                 : "=a"(status) : "t"(a), "m"(b) : "st", "cc");
    return (status & 0x4100u) == 0;
    #endif
}
template<class Real> inline bool Less(Real a, float b) {
    #if defined(__x86_64__)
    return a < static_cast<Real>(b);
    #else
    unsigned short status;
    asm volatile("fcomps %2\n\tfnstsw %%ax"
                 : "=a"(status) : "t"(a), "m"(b) : "st", "cc");
    return (status & 0x4500u) == 0x0100u;
    #endif
}

}  // namespace nfs::ai::capsule_avoidance
