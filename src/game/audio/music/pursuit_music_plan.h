#pragma once
#include "core/original.h"

namespace nfs::audio {
struct SFXObj_PFEATrax;

// Select the pursuit plan from the current reading and the late world mode.
class PursuitMusicPlan final {
public:
    static int NFS_THISCALL Select(SFXObj_PFEATrax*);
};
} // namespace nfs::audio
