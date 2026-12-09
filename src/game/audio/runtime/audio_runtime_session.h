#pragma once

#include "core/original.h"

namespace nfs::audio {

// Audio startup, registry gate, record notifications, and channel service.
class AudioRuntimeSession {
public:
    static int Start(int client, int seed, int registryArgument);
    static int OpenRegistry();
    static unsigned RegistryGate();
    static unsigned UpdateChannel(unsigned channel)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned ServiceChannel(unsigned channel)
        __attribute__((noipa, force_align_arg_pointer));
    static void ReleaseChannelSlot(unsigned channel)
        __attribute__((noipa, force_align_arg_pointer));
    static void ForwardEntries(void* probe, void* record, unsigned index, void* table);

private:
    static int StartIncoming(volatile unsigned* input);
    static void ForwardIncoming(volatile unsigned* input);
};

} // namespace nfs::audio
