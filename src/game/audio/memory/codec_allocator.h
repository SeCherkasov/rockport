#pragma once

namespace nfs::audio {

class CodecAllocator final {
public:
    using AllocateCallback = void*(int);
    using ReleaseCallback = void*(unsigned);

    static AllocateCallback* SetAllocateCallback(AllocateCallback* callback);
    static ReleaseCallback* SetReleaseCallback(ReleaseCallback* callback);
};

}  // namespace nfs::audio
