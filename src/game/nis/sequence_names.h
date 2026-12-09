#pragma once

#include <cstddef>

namespace nfs::nis {

struct NumberedActorNames {
    char carFormat[8];
    char copFormat[8];
    char leadCop[8];
};

static_assert(sizeof(NumberedActorNames) == 0x18);
static_assert(offsetof(NumberedActorNames, copFormat) == 0x08);
static_assert(offsetof(NumberedActorNames, leadCop) == 0x10);

extern const NumberedActorNames nis_scene_actor_names __asm__("nis_scene_actor_names");

enum class ArrestLine : unsigned {
    F07b, F06b, M19b, M06b, F07, F06, M19, M06, F14b, M14b, M07b, F14, M14,
    M07, F23b, M04b, F23, M04, F18b, F02b, M16b, M01b, F18, F02, M16, M01,
    Count,
};

using ArrestLineNames = char[static_cast<unsigned>(ArrestLine::Count)][12];
static_assert(sizeof(ArrestLineNames) == 0x138);

extern const ArrestLineNames nis_arrest_line_names __asm__("nis_arrest_line_names");

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
inline const auto* const kNumberedActorNames =
    reinterpret_cast<const NumberedActorNames*>(0x00893724u);
inline const auto* const kArrestLineNames =
    reinterpret_cast<const ArrestLineNames*>(0x00893980u);
#else
inline constexpr const auto* kNumberedActorNames = &nis_scene_actor_names;
inline constexpr const auto* kArrestLineNames = &nis_arrest_line_names;
#endif

inline const char* ArrestName(ArrestLine line) {
    return (*kArrestLineNames)[static_cast<unsigned>(line)];
}

}  // namespace nfs::nis
