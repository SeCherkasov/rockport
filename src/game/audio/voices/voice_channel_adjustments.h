#pragma once

#include <cstdint>

#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/voices/voice_channel_map.h"

namespace nfs::audio {

// Six rows, from mono through six channels. Keep the six-word stride even
// where a row uses fewer channels. Mono remains zero-initialized.
struct VoiceChannelAdjustmentStorage {
    std::uint16_t words[kVoiceGroupChannelLimit * kVoiceGroupChannelLimit];
};
static_assert(sizeof(VoiceChannelAdjustmentStorage) == 72);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern VoiceChannelAdjustmentStorage voiceChannelAdjustmentStorage;
#endif

class VoiceChannelAdjustments {
public:
    static const unsigned short* Base() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
        return ::nfs::OpaqueAt<const unsigned short>(NFS_AT(bss_009C21F4));
#else
        return ::nfs::OpaqueAt<const unsigned short>(NFS_ADDR(Storage().words));
#endif
    }

    static unsigned short Read(const unsigned short* base, unsigned channels, unsigned channel) {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
        return base[OriginalIndex(channels, channel)];
#else
        if (!Contains(channels, channel)) return 0;
        return base[Index(channels, channel)];
#endif
    }

    static unsigned short ReadVolatile(unsigned channels, unsigned channel) {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
        const unsigned address = NFS_AT(bss_009C21F4) +
            OriginalIndex(channels, channel) * sizeof(unsigned short);
        return *reinterpret_cast<const volatile unsigned short*>(address);
#else
        if (!Contains(channels, channel)) return 0;
        const volatile unsigned short* words = Storage().words;
        return words[Index(channels, channel)];
#endif
    }

    static volatile std::uint16_t* PublishedRow(unsigned channels) {
        return Storage().words + Index(channels, 0);
    }

private:
    static constexpr bool Contains(unsigned channels, unsigned channel) {
        return channels <= kVoiceGroupChannelLimit && channel < channels;
    }

    static constexpr unsigned Index(unsigned channels, unsigned channel) {
        return OriginalIndex(channels - 1u, channel);
    }

    static constexpr unsigned OriginalIndex(unsigned channels, unsigned channel) {
        return channels * kVoiceGroupChannelLimit + channel;
    }

    static VoiceChannelAdjustmentStorage& Storage() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
        return *reinterpret_cast<VoiceChannelAdjustmentStorage*>(0x009c2200u);
#else
        return voiceChannelAdjustmentStorage;
#endif
    }
};

}  // namespace nfs::audio
