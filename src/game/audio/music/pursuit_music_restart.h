#pragma once
#include "core/original.h"

namespace nfs::audio {
struct SFXObj_PFEATrax;
class PursuitMusicRestart final {
public:
    typedef unsigned Word __attribute__((may_alias));
    struct Incoming;
    static unsigned char NFS_THISCALL Check(SFXObj_PFEATrax*, unsigned restartBits);
    static unsigned char CheckIncoming(SFXObj_PFEATrax*, Incoming*);
};
} // namespace nfs::audio
