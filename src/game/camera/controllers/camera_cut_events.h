#pragma once

namespace nfs::camera {
// Publishes the cut tags used by camera transitions and skipped NIS playback.
class CameraCutEventStream {
public:
    static void CompleteRemaining();
};
} // namespace nfs::camera
namespace nfs::world { void CompleteEventTags_47b520(); }
