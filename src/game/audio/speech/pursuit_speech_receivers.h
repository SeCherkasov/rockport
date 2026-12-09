#pragma once

#include "game/audio/original_data/objects.h"
#include "game/audio/speech/pursuit_speech_catalog.h"

namespace nfs::audio::pursuit_speech {

// Original 0x006FD6B0 registers each descriptor with its own CSIS handle.
template <Event Which>
struct ReceiverLocation;

#define PURSUIT_SPEECH_ROW(event, label, registryTag, entryTag, receiver) \
    template <> struct ReceiverLocation<Event::event> : decltype(NFS_COPY_LOCATION(receiver)) {};
#include "game/audio/speech/pursuit_speech_catalog.inc"
#undef PURSUIT_SPEECH_ROW

template <Event Which>
inline ::nfs::Address ReceiverAddress() {
    return ReceiverLocation<Which>::Address();
}

}  // namespace nfs::audio::pursuit_speech
