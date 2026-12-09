#pragma once

#include "core/original.h"

namespace nfs::audio {
struct SFXObj_PFEATrax;
void NFS_THISCALL SFXObj_PFEATrax_MessageStartPathfinder(void*, const void*);
void NFS_STDCALL SFXObj_PFEATrax_MessagePerpBusted(unsigned);

// Configuration, race reset and registered messages for the pursuit stream.
class PursuitMusicControl final {
public:
    typedef unsigned Word __attribute__((may_alias));
    static void NFS_THISCALL RestartRace(SFXObj_PFEATrax* owner);
    static void NFS_THISCALL RefreshSongs(SFXObj_PFEATrax* owner, const void* message);
    static Word NFS_THISCALL ConfigureStream(SFXObj_PFEATrax* owner, void* description);
    static void NFS_THISCALL ReceiveControl(SFXObj_PFEATrax* owner, const void* message);
    static void NFS_THISCALL ReceiveEvent(SFXObj_PFEATrax* owner, const void* message);
    static void NFS_THISCALL ReceivePartUpdate(SFXObj_PFEATrax* owner, const void* message);
    static Word NFS_THISCALL FinishInteractive(SFXObj_PFEATrax* owner, unsigned message);
    static void NFS_THISCALL SwapInteractive(SFXObj_PFEATrax* owner, unsigned message);
};
} // namespace nfs::audio
