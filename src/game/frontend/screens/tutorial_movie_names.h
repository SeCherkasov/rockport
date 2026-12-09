#pragma once

#include <cstddef>

namespace nfs::frontend {

struct TutorialMovieNames {
    char tollbooth[20];
    char speedtrap[20];
    char drag[16];
};

static_assert(sizeof(TutorialMovieNames) == 0x38);
static_assert(offsetof(TutorialMovieNames, speedtrap) == 0x14);
static_assert(offsetof(TutorialMovieNames, drag) == 0x28);

extern const TutorialMovieNames frontend_tutorial_movie_names __asm__("frontend_tutorial_movie_names");

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
inline const auto* const kTutorialMovieNames =
    reinterpret_cast<const TutorialMovieNames*>(0x0089B628u);
#else
inline constexpr const auto* kTutorialMovieNames = &frontend_tutorial_movie_names;
#endif

}  // namespace nfs::frontend
