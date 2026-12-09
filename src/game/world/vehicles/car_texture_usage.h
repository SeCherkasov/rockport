#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

// Observed resource-use record: two independent 87-word lists followed by
// their published counts and fixed texture substitutions. Unknown names stay
// tied to their observed offsets rather than acquiring a guessed purpose.
struct __attribute__((may_alias)) CarTextureUsageRecord {
    static constexpr int kCapacity = 0x57;
    volatile unsigned permanent[kCapacity];
    volatile unsigned temporary[kCapacity];
    volatile int permanentCount;
    volatile int temporaryCount;
    volatile unsigned skinBase, skinNormal, hash_2c8, wheel, spinner, badging;
    volatile unsigned hash_2d8, hash_2dc, unk_2e0;
    volatile unsigned hash_2e4, hash_2e8, hash_2ec, hash_2f0, hash_2f4;
    volatile unsigned hash_2f8, hash_2fc, hash_300, hash_304, hash_308, hash_30c;
    volatile unsigned tyre, rim, rimBlur, hash_31c;
    volatile unsigned skin, skinSecondary, skinCopy, wheelOverride, spinnerOverride;
    volatile unsigned skinName, roof, unk_33c;
    volatile unsigned headlight[6];
    volatile unsigned brakelight[6];
    volatile unsigned hash_370, hash_374, hash_378, shadow;
};
static_assert(sizeof(CarTextureUsageRecord) == 0x380);
static_assert(offsetof(CarTextureUsageRecord, temporary) == 0x15c);
static_assert(offsetof(CarTextureUsageRecord, permanentCount) == 0x2b8);
static_assert(offsetof(CarTextureUsageRecord, skinBase) == 0x2c0);
static_assert(offsetof(CarTextureUsageRecord, headlight) == 0x340);
static_assert(offsetof(CarTextureUsageRecord, shadow) == 0x37c);

struct CarTextureUsageArguments;
struct TemporaryCarTextureArguments;

class CarTextureUsage final {
public:
    static void BuildForRide(CarTextureUsageRecord* usage, void* ride, int frontEnd)
        __attribute__((naked, noinline));
    static int AppendTemporaryReferences(unsigned* output, int count,
                                          int capacity, void* ride)
        __attribute__((naked, noinline));
    // Current compatibility policy: malformed/full tables add nothing.
    // Native full->count is an inherited, intentionally retained departure.
    static int AppendUniqueDelta(volatile unsigned* output, int count,
                                   int capacity, unsigned value);

private:
    static void BuildBorrowed(CarTextureUsageArguments* arguments)
        __attribute__((noipa));
    static int AppendTemporaryBorrowed(TemporaryCarTextureArguments* arguments)
        __attribute__((noipa));
};

}  // namespace nfs::world
