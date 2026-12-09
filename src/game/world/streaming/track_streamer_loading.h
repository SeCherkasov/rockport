#pragma once

#include "core/hook.h"
#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern unsigned char trackLoadingMaintenanceGate;
}
#endif

// Suppress frame and archive maintenance during synchronous section updates.
inline unsigned char& TrackLoadingMaintenanceGate() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::trackLoadingMaintenanceGate;
#else
    return *reinterpret_cast<unsigned char*>(0x00925874u);
#endif
}

// Existing no-stack-argument entry contracts; progress lives on TrackStreamer.
void NFS_THISCALL AdvanceTrackLoading(TrackStreamer* owner);
void NFS_THISCALL AdvanceTrackLoadingTimed(TrackStreamer* owner);
void NFS_THISCALL WaitForTrackLoading(TrackStreamer* owner);
void NFS_THISCALL BlockUntilTrackLoaded(TrackStreamer* owner);
void ServiceTrackLoadingBar();
} // namespace nfs::world
