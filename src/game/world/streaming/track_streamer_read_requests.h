#pragma once

#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;

// File-level staging and individual section reads share the streamer's queue.
class TrackStreamerReadRequests {
public:
    explicit TrackStreamerReadRequests(TrackStreamer& owner) : owner_(owner) {}
    unsigned BeginFile(const char* path);
    unsigned CompleteFile();
    void SubmitSection(void* volatile& actualSection);
private:
    TrackStreamer& owner_;
};

unsigned NFS_THISCALL BeginTrackFileRead(TrackStreamer* owner, const char* path);
unsigned CompleteTrackFileRead(TrackStreamer* owner);
void NFS_THISCALL SubmitTrackSectionRead(TrackStreamer* owner, void* section);
}  // namespace nfs::world
