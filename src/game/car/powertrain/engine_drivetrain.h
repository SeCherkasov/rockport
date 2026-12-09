#if defined(__x86_64__)
#include "game/car/powertrain/native_drivetrain.h"
#else
#pragma once

#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/collections/array.h"
#include <cstddef>

namespace nfs::car {

// Borrowed transmission record prefix. Native indexed reads use the fixed
// data at header+8, including when Array::flags describes another layout.
struct __attribute__((may_alias)) TransmissionRatioTables {
    attrib::Array gearRatios;
    unsigned char unk_08[0x38];
    attrib::Array torqueScales;
};
static_assert(offsetof(TransmissionRatioTables, torqueScales) == 0x40);
static_assert(sizeof(TransmissionRatioTables) == 0x48);

// Raw input packet for ordinary C++ callers. The owner creates its scratch
// separately; the public call does not overwrite these incoming words.
struct InductionBoostInput {
    unsigned engine;
    unsigned induction;
    unsigned rpmBits;
    unsigned spoolBits;
    unsigned tunings;
    unsigned pressure;
};
static_assert(sizeof(InductionBoostInput) == 24);

// Native 66BCC0 borrows all six actual argument words. Four become visible
// F32 scratch: boost, spool point/vacuum ratio, low end, and high end.
struct __attribute__((may_alias)) InductionBoostArguments {
    volatile unsigned engineOrBoost;
    volatile unsigned inductionOrRatio;
    volatile unsigned rpm;
    volatile unsigned spoolOrLow;
    volatile unsigned tunings;
    volatile unsigned pressureOrHigh;
};
static_assert(sizeof(InductionBoostArguments) == 24);
static_assert(offsetof(InductionBoostArguments, pressureOrHigh) == 20);

struct EngineTuning {
    static long double Inertia(const attrib::CollectionHandle* collection,
                               unsigned char driven);
    static long double Boost(InductionBoostInput input);
    static long double InductionBoost(InductionBoostArguments& args,
                                       unsigned& physicalReply);
    // Binding front only: the native contract overwrites incoming homes.
    static long double InductionBoostEntry(void* engine, void* induction,
                                            float rpm, float spool,
                                            void* tunings, float* pressure);
};

struct TransmissionRatioArray {
    // The index is read after Count, from the actual native incoming word.
    static long double Read(attrib::Array* held,
                            const volatile unsigned& originalIndex);
};

}  // namespace nfs::car

#endif
