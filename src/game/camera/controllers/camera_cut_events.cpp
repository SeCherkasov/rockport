#include "core/original_data/shared/angular_and_sample_constants.h"
#include "game/sim/cinematic_storage.h"
#include "game/camera/controllers/camera_cut_events.h"
#include "game/camera/controllers/camera_cut_track.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::str { int Format(char*, const char*, ...); }

namespace nfs::camera {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
struct CutEventSink;
struct CutEventSinkTable {
    unsigned unknown00[0x58 / 4];
    void (NFS_THISCALL *publishTag)(CutEventSink*, const char*);
};
struct __attribute__((may_alias)) CutEventSink {
    const CutEventSinkTable* volatile callbacks;
};

CutEventSink* CurrentSink() {
    return Global<CutEventSink*>(::nfs::sim::CinematicDirectorAddress());
}
void PublishToSink(CutEventSink* sink, int cut) {
    // Retain this sink across formatting; the next cut reads the global again.
    char name[0x40];
    str::Format(name, reinterpret_cast<const char*>(NFS_AT(rdata_00894FD4)), cut);
    const CutEventSinkTable* const callbacks = sink->callbacks;
    callbacks->publishTag(sink, name);
}
int LastCompletedCut(CameraCutTrack* track) {
    float key;
    float next;
    FindSpanAt_47b150(track, &key, &next, nullptr);
    // Span rejection leaves these scratch words untouched in the native body.
    // Read them as x87 memory operands, then narrow once before the search.
    float middle;
    asm volatile("flds %[key]\n\tfadds %[next]\n\tfmuls %[half]\n\tfstps %[middle]"
        : [middle] "=m"(middle)
        : [key] "m"(key), [next] "m"(next),
          [half] "m"(Global<float>(NFS_AT(cameraCurveHalfRecord)))
        : "st", "memory");
    return track->FindSegment(middle);
}
} // namespace

void CameraCutEventStream::CompleteRemaining() {
    CameraCutTrack* const track = Global<CameraCutTrack*>(NFS_AT(iceManagerStorage, 0x24));
    if (track == nullptr) return;
    const int first = LastCompletedCut(track) + 1;
    const int end = track->count;
    for (int cut = first; cut < end; ++cut) {
        CutEventSink* const sink = CurrentSink();
        if (sink != nullptr) PublishToSink(sink, cut);
    }
}
} // namespace nfs::camera
namespace nfs::world {
void CompleteEventTags_47b520() { camera::CameraCutEventStream::CompleteRemaining(); }
} // namespace nfs::world

NFS_BIND_CODE(0x0047b520, nfs::world::CompleteEventTags_47b520);
NFS_DIAGNOSTIC_CODE(0x0047b520, nfs::world::CompleteEventTags_47b520);
