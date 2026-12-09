#pragma once

#include "game/math/legacy/tenvelope.h"

namespace nfs::math {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const float kImpactShakeScale[3];
tEnvelope* DefaultShakerEnvelope();
#else
inline tEnvelope* DefaultShakerEnvelope() {
    return reinterpret_cast<tEnvelope*>(0x008f83d0u);
}
#endif

}  // namespace nfs::math
