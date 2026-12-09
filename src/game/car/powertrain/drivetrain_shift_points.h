#pragma once

#include <cstddef>

namespace nfs::car {

// Native 673400 reuses the sixth actual stack word for each gear ratio.
// The owner and primary-output words remain late inputs; engine, induction,
// and the secondary-output cursor are held at their original sample points.
struct __attribute__((may_alias)) ShiftPointArguments {
    volatile unsigned transmission;
    volatile unsigned engine;
    volatile unsigned induction;
    volatile unsigned primary;
    volatile unsigned secondary;
    volatile unsigned capacityOrRatio;
};
static_assert(sizeof(ShiftPointArguments) == 24);
static_assert(offsetof(ShiftPointArguments, capacityOrRatio) == 20);

struct DrivetrainShiftPoints {
    // The full native reply carries success in AL. Ordinary C++ callers get
    // independent mutable scratch rather than destructive by-value homes.
    static unsigned Compute(void* transmission, void* engine, void* induction,
                            float* primary, float* secondary, unsigned capacity);
    static unsigned ComputeBorrowed(ShiftPointArguments& args);
    // Binding front only: borrows and changes the actual six input words.
    static unsigned Entry(void*, void*, void*, float*, float*, unsigned);
};

}  // namespace nfs::car
