#pragma once
#include "core/original.h"

namespace nfs::audio {
struct SFXObj_PFEATrax;

// The path envelope held by the pursuit music object while world state ten
// enters or leaves. The native entry borrows its original mutable step word.
class PursuitStateEnvelope {
public:
    typedef unsigned Word __attribute__((may_alias));
    static int NFS_THISCALL Update(SFXObj_PFEATrax*, unsigned stepBits);
    static int UpdateIncoming(SFXObj_PFEATrax*, volatile Word* stepBits);
};
} // namespace nfs::audio
