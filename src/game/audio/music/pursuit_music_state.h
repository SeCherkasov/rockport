#pragma once
#include "core/original.h"

namespace nfs::audio {
struct SFXObj_PFEATrax;

// One pursuit-music turn. The result preserves the native physical EAX reply;
// on early exits it can be a selector, flags or a weight-block address.
class PursuitMusicState final {
public:
    typedef unsigned Word __attribute__((may_alias));
    static unsigned NFS_THISCALL Update(SFXObj_PFEATrax*, unsigned stepBits);
    static unsigned UpdateIncoming(SFXObj_PFEATrax*, volatile Word* stepBits);
};
} // namespace nfs::audio
