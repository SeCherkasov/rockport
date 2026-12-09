#pragma once

#include "game/math/calculation.h"
#include "game/race/racers/racer_info.h"

#include <cstdint>

namespace nfs::race {

// The second original formal word is reused as float scratch after the source
// query. Native callers retain its pointer width until that query completes.
struct __attribute__((may_alias)) PostRaceRatingArguments {
    unsigned first;
    std::uintptr_t second;

    float First() const volatile { return __builtin_bit_cast(float, first); }
    float Second() const volatile { return __builtin_bit_cast(float, static_cast<unsigned>(second)); }
    void First(float value) volatile { first = __builtin_bit_cast(unsigned, value); }
    void Second(float value) volatile { second = __builtin_bit_cast(unsigned, value); }
};
#if !defined(__x86_64__)
static_assert(sizeof(PostRaceRatingArguments) == 8);
static_assert(offsetof(PostRaceRatingArguments, second) == 4);
#endif

// All providers are required. They borrow live race/profile state and may
// change the formal work words or any fields observed by the next query.
struct PostRaceRatingQueries {
    RacerInfo* (*racerAt)(void* context, unsigned index);
    unsigned (*userMode)(void* context);
    unsigned char (*ratingDisabled)(const void* parameters);
    unsigned (*raceKind)(void* context);
    unsigned char (*sourceReady)(void* context, void* source);
    int (*lapCount)(const void* parameters);
    unsigned short* (*profileFraction)(void* context);
};

struct PostRaceRatingRuntime {
    void* context;
    volatile unsigned char& adjusted;
    const volatile int& mode;
    const volatile int& racerCount;
    const volatile unsigned& racePhase;
    void* const volatile& parameters;
    const volatile float& totalLength;
    volatile float& rating;
    const PostRaceRatingQueries& queries;
};

void AdjustPostRaceRating(const PostRaceRatingRuntime& runtime, volatile PostRaceRatingArguments& arguments);
unsigned short EncodeRatingFraction(float value);

} // namespace nfs::race
