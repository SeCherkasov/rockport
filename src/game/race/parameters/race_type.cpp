#include "game/race/parameters/race_type_view.h"
#if !defined(__x86_64__)
#include "game/race/parameters/race_parameters.h"
#endif

namespace nfs::str { int Compare(const char*, const char*); }
namespace nfs::race {
namespace {
struct RaceTypeEntry {
    const char* name;
    int id;
};
#if !defined(__x86_64__)
static_assert(sizeof(RaceTypeEntry) == 8);
#endif

constexpr int kRaceTypeCount = 11;
constexpr RaceTypeEntry kRaceTypes[kRaceTypeCount] = {
    {"circuit", 1},
    {"p2p", 0},
    {"drag", 2},
    {"knockout", 3},
    {"tollbooth", 4},
    {"speedtrap", 5},
    {"cashgrab", 7},
    {"checkpointrace", 6},
    {"challenge", 8},
    {"speedtrapjump", 9},
    {"milestonejump", 10},
};
int Decode(const char* name) {
    const auto& types = kRaceTypes;
    for (const RaceTypeEntry& type : types) {
        if (str::Compare(name, type.name) == 0) {
            return type.id;
        }
    }
    return -1;
}
}

int RaceTypeView::RaceType() const {
    if (const PackedRaceRecord* const packed = record)
        return static_cast<signed char>(packed->unk_2b);
    return Decode(attributes->ReadName());
}

#if !defined(__x86_64__)
// 0x005FAA20. Packed ids are signed; the table maps names to ids rather
// than relying on their order (cashgrab and checkpointrace are reversed).
int RaceParameters::RaceType() const {
    if (const PackedRaceRecord* const packed = record)
        return static_cast<signed char>(packed->unk_2b);
    return Decode(Read<const char*>(0x0f6bcde1u));
}
#endif
}  // namespace nfs::race
