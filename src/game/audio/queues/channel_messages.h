#pragma once

namespace nfs::audio {

// Message admission, slot replacement and ownership transfer to channel queues.
class AudioChannelMessages final {
public:
    static int ClaimSlot(unsigned priority, unsigned channel);
    static int Deliver(void* message);
    static int Post(int kind, int count, ...);
private:
    typedef unsigned Word __attribute__((may_alias));
    struct DeliveryFrame;
    static int ClaimIncoming(volatile Word* input);
    static int DeliverIncoming(volatile Word* input, DeliveryFrame* frame);
    static int PostIncoming(volatile Word* input);
};

} // namespace nfs::audio
