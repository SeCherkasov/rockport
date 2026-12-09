#pragma once

namespace nfs::game {

// Optional deferred-frame provider. The shipped PC provider rejects requests
// with zero; it never invokes or takes ownership of the supplied callback.
class FrameDeferral {
public:
    static unsigned Submit(unsigned callback, unsigned deferral,
                           unsigned first, unsigned second);
};

}  // namespace nfs::game
