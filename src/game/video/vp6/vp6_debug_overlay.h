#pragma once

namespace nfs::video {

class Vp6DebugOverlay final {
public:
    static int Write(void* decoder, unsigned offset, const char* format, ...);
};

}  // namespace nfs::video
