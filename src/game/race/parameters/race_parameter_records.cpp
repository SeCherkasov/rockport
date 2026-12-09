#if !defined(__x86_64__)
#include "game/race/status/race_publication.h"
#include "game/frontend/flow/availability_override.h"
#endif
#if defined(__x86_64__)
#include <emmintrin.h>
#endif
#include "game/race/parameters/packed_race_number.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hash.h"
#include "core/original.h"

namespace nfs::str { int Compare(const char*, const char*); }

namespace nfs::race {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using AvailabilityCheck = unsigned char NFS_THISCALL(void*, unsigned);

struct RaceRegion {
    const char* name;
    int index;
};
using RaceRegionTable = RaceRegion[3];
#if !defined(__x86_64__)
static_assert(sizeof(RaceRegion) == 8);
#endif

const RaceRegionTable& RaceRegions() {
    static constexpr RaceRegionTable regions = {{"college", 0}, {"coastal", 1}, {"city", 2}};
    return regions;
}
}

int RaceParameters::RegionIndex() const {
    if (const PackedRaceRecord* const packed = record) {
        return packed->regionIndex;
    }
    const char* const name = Read<const char*>(0xcb01e454u);
    for (const auto& row : RaceRegions()) {
        if (::nfs::str::Compare(name, row.name) == 0) {
            return row.index;
        }
    }
    return -1;
}

bool RaceParameters::RecordBit() const {
    if (const PackedRaceRecord* const packed = record) {
        return ((packed->flags >> 3) & 1u) != 0;
    }
    Refresh();
    return false;
}

math::Calculation RaceParameters::CashValue() const {
    if (const PackedRaceRecord* const packed = record) {
        return PackedRaceNumber::Decode(packed->cashValue);
    }
    return Read<float>(0xd8baa07bu);
}

int RaceParameters::RecordInteger() const {
    if (const PackedRaceRecord* const packed = record) {
        return packed->unk_20;
    }
    return Read<int>(0xdb89ab5cu);
}

math::Calculation RaceParameters::RecordScalar() const {
    if (const PackedRaceRecord* const packed = record) {
        return PackedRaceNumber::Decode(packed->unk_0e);
    }
    return Read<float>(0x4e90219du);
}

unsigned RaceParameters::NameHash() const {
    if (const PackedRaceRecord* const packed = record) {
        return packed->nameHash;
    }
    const char* const text = Read<const char*>(0x704f72e8u);
    if (text != nullptr && text[0] != '\0') {
        return ::nfs::HashString(text);
    }
    return 0;
}

int RaceParameters::BandIndex() const {
    const int value = Read<int>(0x88a7e3beu);
    if (value < 0x22) { return 0; }
    return value >= 0x43 ? 2 : 1;
}

int RaceParameters::PackedInteger() const {
    if (const PackedRaceRecord* const packed = record) {
        const math::Calculation value = PackedRaceNumber::Decode(packed->unk_24);
#if defined(__x86_64__)
        return _mm_cvttsd_si32(_mm_set_sd(value));
#else
        return static_cast<int>(value);
#endif
    }
    return static_cast<int>(Read<unsigned>(0x477ec5aau));
}

math::Calculation RaceParameters::NormalizedScalar() const {
    if (const PackedRaceRecord* const packed = record) {
        volatile float slot = static_cast<float>(packed->unk_26);
        const float numerator = slot;
        const unsigned denominator = PackedRaceNumber::RatioScale();
        return math::WithPrecision([&]<class Real>() -> math::Calculation {
            // FILD32 loads the denominator exactly before the rounded operation.
            return static_cast<Real>(static_cast<math::Calculation>(numerator) /
                                     static_cast<math::Calculation>(denominator));
        });
    }
    return Read<float>(0xf9120d73u);
}

int RaceParameters::BandIndexOrCops() const {
    if (const PackedRaceRecord* const packed = record) {
        return packed->unk_2a;
    }
    const int value = Read<int>(0xdbc08d32u);
    if (value == 0) { return CopsEnabled() != 0 ? 1 : 0; }
    if (value < 0x22) { return 1; }
    return value >= 0x43 ? 3 : 2;
}

unsigned RaceParameters::EventHash() const {
    if (const PackedRaceRecord* const packed = record) {
        return packed->eventHash;
    }
    return ::nfs::HashString(Read<const char*>(0xa78403ecu));
}

float RaceParameters::RaceLengthMeters() const {
    if (const PackedRaceRecord* const packed = record) {
        return packed->raceLengthMeters;
    }
    return Read<float>(0x7c11c52eu);
}

int RaceParameters::LapCount() const {
    if (const PackedRaceRecord* const packed = record) {
        return packed->lapCount;
    }
    return Read<unsigned>(0x0ebdc165u);
}

const char* RaceParameters::EventID() const {
    if (const PackedRaceRecord* const packed = record) {
        return reinterpret_cast<const char*>(packed) + 4;
    }
    return Read<const char*>(0xa78403ecu);
}

#if !defined(__x86_64__)
unsigned char RaceParameters::IsAvailable(void* parameters, int kind) {
    if (::nfs::frontend::ContentAvailabilityOverride::Byte() != 0u) { return 1u; }
    const auto* const settings = static_cast<const RaceParameters*>(parameters);
    if (kind == 0) {
        if (settings->ReadFlag(0xa4e6fcfdu, 14u) != 0u) { return 0u; }
        void* database = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
        return ::nfs::CodeAt<AvailabilityCheck>(0x00565da0u)(database, settings->EventHash());
    }
    if (kind == 1) {
        void* database = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
        return ::nfs::CodeAt<AvailabilityCheck>(0x00565db0u)(database, settings->EventHash());
    }
    if (kind == 2) {
        void* database = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
        if (::nfs::CodeAt<AvailabilityCheck>(0x00565d90u)(database, settings->EventHash()) == 0u) {
            return 0u;
        }
        database = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
        if (::nfs::CodeAt<AvailabilityCheck>(0x0050df90u)(database, settings->EventHash()) != 0u) {
            return 0u;
        }
        return 1u;
    }
    return 0u;
}

#endif

}  // namespace nfs::race
