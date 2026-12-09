#include "game/frontend/scripts/fekeytrack.h"
#include "game/frontend/scripts/fescript.h"

#include "core/hook.h"

NFS_BIND_CODE(0x005bdda0, nfs::frontend::FEKeyTrack::Sample);
NFS_DIAGNOSTIC_CODE(0x005bdda0, nfs::frontend::FEKeyTrack::Sample);
NFS_BIND_CODE(0x005bddd0, nfs::frontend::FEKeyTrack::SampleUntilFinished);
NFS_DIAGNOSTIC_CODE(0x005bddd0, nfs::frontend::FEKeyTrack::SampleUntilFinished);
NFS_BIND_CODE(0x005bde50, nfs::frontend::FEScript::SampleTrack);
NFS_DIAGNOSTIC_CODE(0x005bde50, nfs::frontend::FEScript::SampleTrack);
NFS_BIND_CODE(0x005c07b0, nfs::frontend::FEScript::SampleTrackToObject);
NFS_DIAGNOSTIC_CODE(0x005c07b0, nfs::frontend::FEScript::SampleTrackToObject);
