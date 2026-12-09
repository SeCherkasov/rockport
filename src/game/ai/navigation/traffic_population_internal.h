#pragma once

#include "game/ai/navigation/aitrafficmanager.h"

namespace nfs::ai::traffic_population {
using Word __attribute__((may_alias)) = unsigned;
inline volatile Word& Raw(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
inline unsigned Address(const void* object) {
    return reinterpret_cast<unsigned>(object);
}
inline void* Pointer(unsigned address) { return reinterpret_cast<void*>(address); }
inline float Float(unsigned word) { return __builtin_bit_cast(float, word); }
inline unsigned Bits(float value) { return __builtin_bit_cast(unsigned, value); }
inline int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
template<class Function> Function* Slot(void* object, unsigned offset) {
    const unsigned table = Raw(Address(object));
    return reinterpret_cast<Function*>(Raw(table + offset));
}
inline unsigned Rounded(long double value) {
    unsigned word;
    asm volatile("fstps %0" : "=m"(word) : "t"(value) : "st", "memory");
    return word;
}
inline void Store(unsigned address, long double value) {
    asm volatile("fstps %0" : "=m"(Raw(address)) : "t"(value) : "st", "memory");
}
inline void AddBudget(volatile float& budget, long double amount) {
    asm volatile("fadds %0\n\tfstps %0"
        : "+m"(budget) : "t"(amount) : "st", "memory");
}
using Flag = unsigned char NFS_THISCALL(void*);
using Part = void* NFS_THISCALL(void*);
using Command = void NFS_THISCALL(void*);

struct RacePopulationSettings {
    unsigned char unk_0[0x1960];
    volatile int mode;
    unsigned char unk_1964[0x2be8];
    volatile int percentage;
    void* volatile pattern;
};
static_assert(offsetof(RacePopulationSettings, mode) == 0x1960);
static_assert(offsetof(RacePopulationSettings, percentage) == 0x454c);
static_assert(offsetof(RacePopulationSettings, pattern) == 0x4550);

// Native observer scratch: the mean reuses count and the following word.
// A callback can retain its matrix/vector addresses, so they stay in one frame.
struct ObserverSample {
    unsigned count;
    unsigned secondCoordinate;
    unsigned sum[3];
    unsigned vector[3];
    unsigned matrix[16];
};
static_assert(sizeof(ObserverSample) == 0x60);
static_assert(offsetof(ObserverSample, sum) == 8);
static_assert(offsetof(ObserverSample, vector) == 0x14);
static_assert(offsetof(ObserverSample, matrix) == 0x20);
}  // namespace nfs::ai::traffic_population
