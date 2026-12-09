#pragma once

namespace nfs::world {

// All track-region label formatters share four rotating 16-byte buffers.
char* AcquireTrackSectionLabelBuffer();

}  // namespace nfs::world
