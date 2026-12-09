#include "game/audio/runtime/audio_runtime_session.h"
#include "game/audio/banks/message_bank_storage.h"
#include "game/audio/queues/channel_slots.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
volatile unsigned& ChannelServiceGuard() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009C29EC));
}

bool RetireAssignedSlot(unsigned channel, int slot) {
    MessageBankStorage::ClearChannel(channel);
    const int pending = AudioChannelSlots::PickEntry(slot);
    AudioChannelSlots::Release(slot);
    return pending != 0;
}
} // namespace

void AudioRuntimeSession::ReleaseChannelSlot(unsigned channel) {
    if (ChannelServiceGuard() == 0) {
        ChannelServiceGuard() = 1;
        if (channel < 8u) {
            // Eight working channels refer to sixteen separate pending slots.
            const int slot = AudioChannelSlots::AssignedSlot(channel);
            if (slot >= 0 && slot < 16 && RetireAssignedSlot(channel, slot))
                UpdateChannel(channel);
        }
    }
    // Native AND clears the shared latch even on a reentrant refusal.
    ChannelServiceGuard() = ChannelServiceGuard() & 0u;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0083204b, nfs::audio::AudioRuntimeSession::ReleaseChannelSlot);
NFS_DIAGNOSTIC_CODE(0x0083204b, nfs::audio::AudioRuntimeSession::ReleaseChannelSlot);
