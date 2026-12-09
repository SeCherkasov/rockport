#pragma once

#include "core/original.h"

namespace nfs::audio {
struct SFXObj_PFEATrax;

// Eligibility and phase transitions for the existing pursuit music stream.
// Both native operations answer AL only; higher EAX has no public contract.
class PursuitMusicTransitions final {
public:
    typedef unsigned Word __attribute__((may_alias));
    static unsigned char NFS_THISCALL Start(SFXObj_PFEATrax* owner);
    static unsigned char NFS_THISCALL AdvancePhase(SFXObj_PFEATrax* owner);
};
} // namespace nfs::audio
