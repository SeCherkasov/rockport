#pragma once

namespace nfs::audio {

class AudioChannelQueue final {
public:
    static int Drain(unsigned channel);
    static int DrainDefault();
private:
    typedef unsigned Word __attribute__((may_alias));
    struct DrainFrame;
    static int DrainIncoming(volatile Word* input, DrainFrame* frame);
};

} // namespace nfs::audio
