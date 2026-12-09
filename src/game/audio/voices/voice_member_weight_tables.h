#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

struct VoiceMemberWeightTables {
    float levelScale;
    unsigned char primaryRemainder[142];
    unsigned char secondary[42];
};
static_assert(sizeof(VoiceMemberWeightTables) == 188);
static_assert(offsetof(VoiceMemberWeightTables, secondary) == 0x92);

extern NFS_COPY_READONLY VoiceMemberWeightTables voiceMemberWeightTables __asm__("voiceMemberWeightTables");

inline unsigned VoiceMemberLevelScaleAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(rdata_008C5CA8);
#else
    return NFS_ADDR(voiceMemberWeightTables.levelScale);
#endif
}

// The primary byte table starts in the upper two bytes of levelScale.
inline unsigned PrimaryVoiceMemberWeights() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(rdata_008C5CA8, 2);
#else
    return NFS_ADDR(voiceMemberWeightTables) + 2;
#endif
}

inline unsigned SecondaryVoiceMemberWeights() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(rdata_008C5CA8, 0x92);
#else
    return NFS_ADDR(voiceMemberWeightTables.secondary);
#endif
}

}  // namespace nfs::audio
