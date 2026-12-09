#pragma once

namespace nfs::net {

// Owns the 'pans' channel answer policy. Session and channel owner are borrowed.
class PansChannelAnswers final {
public:
    static void* Attach(void* session, int index, void* channelOwner);

    // Descriptor callback: cdecl, three stack words, caller cleanup.
    static void Deliver(void* session, unsigned* notice, void* channelOwner)
        __attribute__((naked, noipa));

private:
    struct Incoming;
    static void* Complete(const Incoming* incoming)
        __attribute__((noipa, force_align_arg_pointer));
};

}  // namespace nfs::net
