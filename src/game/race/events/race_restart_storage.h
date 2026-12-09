#pragma once

#include <cstddef>

namespace nfs::copy {

struct RaceRestartFlag {
    unsigned char value;
    unsigned char unk_01[3];
};
static_assert(sizeof(RaceRestartFlag) == 4);
static_assert(offsetof(RaceRestartFlag, value) == 0);

extern RaceRestartFlag raceRestartFlag __asm__("raceRestartFlag");

}  // namespace nfs::copy

namespace nfs::race {

inline unsigned char& RaceRestartPending() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<unsigned char*>(0x0091CF28u);
#else
    return copy::raceRestartFlag.value;
#endif
}

}  // namespace nfs::race
