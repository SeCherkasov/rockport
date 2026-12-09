#pragma once

#include "core/original.h"
#include "game/frontend/screens/track_selection_screen.h"

namespace nfs::frontend {

// UI_OLViewTrack.fng, table89EFF8. This view adds no storage to its owned base.
struct __attribute__((may_alias)) OnlineTrackViewScreen {
    TrackSelectionScreen base;

    static OnlineTrackViewScreen* __attribute__((naked, noipa)) Create(void* setup);
    static OnlineTrackViewScreen* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Construct(OnlineTrackViewScreen* self, void* setup);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        DestroyEntry(OnlineTrackViewScreen* self);
    static OnlineTrackViewScreen* NFS_THISCALL __attribute__((naked, noipa))
        Delete(OnlineTrackViewScreen* self, unsigned flags);

    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Refresh(OnlineTrackViewScreen* self);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        RefillTracks(OnlineTrackViewScreen* self);

private:
    void BindTrackMap();
    race::RaceParameters* FindSelectedRace();
    void LinkSelectedRace(race::RaceParameters* race);
    void PublishSelectedRace();
    struct Lifetime;
    static OnlineTrackViewScreen* __attribute__((noipa, force_align_arg_pointer))
        CreateBorrowed(void* const volatile& setup);
    static OnlineTrackViewScreen* __attribute__((noipa, force_align_arg_pointer))
        DeleteFromFlags(OnlineTrackViewScreen* self, const volatile unsigned char& flags);
};
static_assert(sizeof(OnlineTrackViewScreen) == 0x114);
static_assert(offsetof(OnlineTrackViewScreen, base) == 0);
static_assert(offsetof(TrackSelectionScreen, base) + offsetof(BaseScreen, packageName) == 0x10);
static_assert(offsetof(TrackSelectionScreen, selected) == 0x104);
static_assert(offsetof(TrackSelectionScreen, selectedRace) == 0x108);
static_assert(offsetof(TrackSelectionScreen, mapWidget) == 0x10c);

}  // namespace nfs::frontend
