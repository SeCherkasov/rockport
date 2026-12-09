#include "game/race/parameters/packed_race_number.h"
#include "game/race/parameters/race_packing.h"

#if !defined(__x86_64__)
#include "game/race/parameters/race_parameters.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original.h"
#include "core/original_data/shared/numeric_primitives.h"
#endif

namespace nfs::str { char* CopyBounded(char*, const char*, int); }
namespace nfs::race {
namespace {
float ByteMaximum() {
#if defined(__x86_64__)
    return 255.0f;
#else
    return *reinterpret_cast<const float*>(NFS_AT(sharedUnsignedByteMaximum));
#endif
}

unsigned char ScaledByte(float component) {
    const float scale = ByteMaximum();
    return math::WithPrecision([&]<class Real>() {
        return static_cast<unsigned char>(
            static_cast<long long>(static_cast<Real>(component) * static_cast<Real>(scale)));
    });
}
math::Calculation ScaleBeforePublishing(float component, unsigned char* previous,
                                 unsigned char value) {
    const float scale = ByteMaximum();
#if defined(__x86_64__)
    math::Calculation product = math::WithPrecision([&]<class Real>() -> math::Calculation {
        return static_cast<Real>(component) * static_cast<Real>(scale);
    });
    // The preceding product is evaluated before publishing the previous byte,
    // including when an unmasked arithmetic exception interrupts the write.
    asm volatile("" : "+x"(product) : : "memory");
    *previous = value;
#else
    math::Calculation product;
    // 0x00600FD8..0x00601006 computes each next product before publishing
    // the previous integer. Keep that ordering even for x87 exceptions.
    asm volatile("flds %[component]\n\tfmuls %[scale]\n\tmovb %b[value], %[previous]"
        : "=t"(product), [previous] "=m"(*previous)
        : [component] "m"(component), [scale] "m"(scale), [value] "q"(value)
        : "memory");
#endif
    return product;
}
void AppendFlag(PackedRaceRecord& out, bool enabled, unsigned mask) {
    // Load after the reader: loading a pending vault can modify this record.
    out.flags |= enabled ? mask : 0u;
}
}

// 0x00600CD0. The record is also the save format; writes and attribute reads
// stay ordered even when the destination aliases the current packed record.
void PackRaceRecord(const RacePackingQueries& queries, PackedRaceRecord* out) {
    if (out == nullptr) { return; }
    out->collectionKey = queries.collectionKey(queries.context);
    out->eventHash = queries.eventHash(queries.context);
    out->unk_20 = static_cast<short>(queries.recordInteger(queries.context));
    out->raceLengthMeters = queries.raceLengthMeters(queries.context);

    // Native FST32 precedes the count callback and wide integer product.
    volatile float ratio = static_cast<float>(queries.normalizedScalar(queries.context));
    const int count = static_cast<int>(PackedRaceNumber::RatioScale());
    out->unk_26 = math::WithPrecision([&]<class Real>() {
        const Real product = static_cast<Real>(static_cast<math::Calculation>(count) * ratio);
        return static_cast<unsigned short>(static_cast<long long>(product));
    });
    out->unk_24 = PackedRaceNumber::Encode(static_cast<float>(queries.packedInteger(queries.context)));
    out->cashValue = PackedRaceNumber::Encode(static_cast<float>(queries.cashValue(queries.context)));
    out->nameHash = queries.nameHash(queries.context);
    out->unk_0e = PackedRaceNumber::Encode(static_cast<float>(queries.recordScalar(queries.context)));
    out->lapCount = static_cast<unsigned char>(queries.lapCount(queries.context));
    out->unk_2a = static_cast<signed char>(queries.bandIndexOrCops(queries.context));
    out->unk_2b = static_cast<unsigned char>(queries.raceType(queries.context));
    out->regionIndex = static_cast<unsigned char>(queries.regionIndex(queries.context));

    out->flags = 0;
    AppendFlag(*out, queries.readFlag(queries.context, 0xb39ed8c3u, 0), 0x00001u);
    AppendFlag(*out, queries.readFlag(queries.context, 0x39509746u, 1), 0x00002u);
    AppendFlag(*out, queries.readFlag(queries.context, 0xea855eafu, 2), 0x00004u);
    AppendFlag(*out, queries.recordBit(queries.context), 0x00008u);
    AppendFlag(*out, queries.readFlag(queries.context, 0x8cb01abfu, 4), 0x00010u);
    AppendFlag(*out, queries.readFlag(queries.context, 0xff5ee5d6u, 5), 0x00020u);
    AppendFlag(*out, queries.readFlag(queries.context, 0xf2fe50d7u, 6), 0x00040u);
    AppendFlag(*out, queries.readFlag(queries.context, 0x2b1f54f6u, 7), 0x00080u);
    AppendFlag(*out, queries.readFlag(queries.context, 0x6a9a6f5bu, 8), 0x00100u);
    AppendFlag(*out, queries.readFlag(queries.context, 0x5ec1880fu, 9), 0x00200u);
    AppendFlag(*out, queries.readFlag(queries.context, 0x9e7a18ceu, 10), 0x00400u);
    AppendFlag(*out, queries.readFlag(queries.context, 0x3918e889u, 11), 0x00800u);
    AppendFlag(*out, queries.readFlag(queries.context, 0x0e47fe63u, 12), 0x01000u);

#if defined(__x86_64__)
    constexpr float threshold = 0.8f;
#else
    const float& threshold = *reinterpret_cast<const float*>(NFS_AT(sharedFloat0p8));
#endif
    AppendFlag(*out, queries.readFloat(queries.context, 0x9dff3c3du) > threshold, 0x02000u);
    AppendFlag(*out, queries.readFlag(queries.context, 0xa4e6fcfdu, 14), 0x04000u);
    AppendFlag(*out, queries.readFlag(queries.context, 0x1c650104u, 15), 0x08000u);
    AppendFlag(*out, queries.isCollectorsEdition(queries.context), 0x10000u);

    // These are separate native reads. Do not fold the second comparison
    // into the first or write flags when the final comparison fails.
    if (queries.readFloat(queries.context, 0x9dff3c3du) >= threshold) {
        out->flags |= 0x02000u;
    } else if (queries.readFloat(queries.context, 0x9dff3c3du) >=
#if defined(__x86_64__)
               0.0f) {
#else
               *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero))) {
#endif
        out->flags |= 0x20000u;
    }

    const unsigned zero = 0;
    const unsigned short zeroTail = 0;
    __builtin_memcpy(out->unk_04, &zero, sizeof(zero));
    __builtin_memcpy(out->unk_04 + 4, &zero, sizeof(zero));
    __builtin_memcpy(out->unk_04 + 8, &zeroTail, sizeof(zeroTail));
    str::CopyBounded(reinterpret_cast<char*>(out->unk_04), queries.eventID(queries.context), 10);

    float bounds[4] = {};
    queries.boundingBox(queries.context, bounds, bounds + 2);
    unsigned char previous = ScaledByte(bounds[0]);
    math::Calculation product = ScaleBeforePublishing(bounds[1], &out->boundsLowFirst, previous);
    previous = static_cast<unsigned char>(static_cast<long long>(product));
    product = ScaleBeforePublishing(bounds[2], &out->boundsLowSecond, previous);
    previous = static_cast<unsigned char>(static_cast<long long>(product));
    product = ScaleBeforePublishing(bounds[3], &out->boundsHighFirst, previous);
    out->boundsHighSecond = static_cast<unsigned char>(static_cast<long long>(product));
}

#if !defined(__x86_64__)
void RaceParameters::PackRecord(PackedRaceRecord* out) const {
    const RacePackingQueries queries{
        this,
        [](const void* context) -> unsigned {
            return static_cast<const RaceParameters*>(context)->CollectionKey();
        },
        [](const void* context) -> unsigned {
            return static_cast<const RaceParameters*>(context)->EventHash();
        },
        [](const void* context) -> int {
            return static_cast<const RaceParameters*>(context)->RecordInteger();
        },
        [](const void* context) -> float {
            return static_cast<const RaceParameters*>(context)->RaceLengthMeters();
        },
        [](const void* context) -> math::Calculation {
            return static_cast<const RaceParameters*>(context)->NormalizedScalar();
        },
        [](const void* context) -> int {
            return static_cast<const RaceParameters*>(context)->PackedInteger();
        },
        [](const void* context) -> math::Calculation {
            return static_cast<const RaceParameters*>(context)->CashValue();
        },
        [](const void* context) -> unsigned {
            return static_cast<const RaceParameters*>(context)->NameHash();
        },
        [](const void* context) -> math::Calculation {
            return static_cast<const RaceParameters*>(context)->RecordScalar();
        },
        [](const void* context) -> int {
            return static_cast<const RaceParameters*>(context)->LapCount();
        },
        [](const void* context) -> int {
            return static_cast<const RaceParameters*>(context)->BandIndexOrCops();
        },
        [](const void* context) -> int {
            return static_cast<const RaceParameters*>(context)->RaceType();
        },
        [](const void* context) -> int {
            return static_cast<const RaceParameters*>(context)->RegionIndex();
        },
        [](const void* context, unsigned key, unsigned bit) {
            return static_cast<const RaceParameters*>(context)->ReadFlag(key, bit);
        },
        [](const void* context) {
            return static_cast<const RaceParameters*>(context)->RecordBit();
        },
        [](const void* context, unsigned key) {
            return static_cast<const RaceParameters*>(context)->Read<float>(key);
        },
        [](const void* context) {
            return static_cast<const RaceParameters*>(context)->IsCollectorsEdition();
        },
        [](const void* context) {
            return static_cast<const RaceParameters*>(context)->EventID();
        },
        [](const void* context, float* low, float* high) {
            static_cast<const RaceParameters*>(context)->BoundingBox(low, high);
        }
    };
    PackRaceRecord(queries, out);
}
#endif
}  // namespace nfs::race
