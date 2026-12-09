#pragma once

namespace nfs::ai {

struct SpawnCandidateOrdering {
    unsigned char reversed;
    unsigned char reserved[3];
};
static_assert(sizeof(SpawnCandidateOrdering) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SpawnCandidateOrdering spawnCandidateOrdering __asm__("spawnCandidateOrdering");
#endif

inline unsigned char& SpawnCandidatesReversed() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return spawnCandidateOrdering.reversed;
#else
    return reinterpret_cast<SpawnCandidateOrdering*>(0x0090d5e8u)->reversed;
#endif
}

}  // namespace nfs::ai
