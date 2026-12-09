#pragma once

#include "core/original.h"

namespace nfs::audio {
struct SFXObj_PFEATrax;

// Advances the existing idle, playing and pending stream states. It retains
// the caller's actual step word until a state transition consumes it.
class PursuitMusicStreamState final {
public:
    typedef unsigned Word __attribute__((may_alias));
    static void NFS_THISCALL Advance(SFXObj_PFEATrax* owner, Word stepBits);
    static void AdvanceIncoming(SFXObj_PFEATrax* owner, volatile Word* stepBits);
};
} // namespace nfs::audio
