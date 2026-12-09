#pragma once

namespace nfs::copy {

// The startup option updates the first word; retain the original tail.
struct SkipMoviesRecord {
    unsigned enabled;
    unsigned char unk_04[8];
};
static_assert(sizeof(SkipMoviesRecord) == 12);

extern unsigned reducedStreamingBudget __asm__("reducedStreamingBudget");
extern unsigned retailOnlineEnabled __asm__("retailOnlineEnabled");
extern SkipMoviesRecord retailSkipMovies __asm__("retailSkipMovies");

namespace raw {
extern unsigned char reducedStreamingBudget[] __asm__("reducedStreamingBudget");
extern unsigned char retailOnlineEnabled[] __asm__("retailOnlineEnabled");
extern unsigned char retailSkipMovies[] __asm__("retailSkipMovies");
}

namespace at {
inline constexpr unsigned reducedStreamingBudget = 0x00926060u;
inline constexpr unsigned retailOnlineEnabled = 0x00926110u;
inline constexpr unsigned retailSkipMovies = 0x00926144u;
}

}  // namespace nfs::copy
