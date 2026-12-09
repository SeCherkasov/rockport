#pragma once
#include "core/original.h"
namespace nfs::audio {
struct SFXObj_PFEATrax;
// Owns pursuit music construction and the matching subscription/base teardown.
class PursuitMusicConstruction final {
public:
    static SFXObj_PFEATrax* NFS_THISCALL Construct(SFXObj_PFEATrax* owner);
    static void NFS_THISCALL Destroy(SFXObj_PFEATrax* owner);
};
} // namespace nfs::audio
