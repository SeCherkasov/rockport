#include "game/audio/banks/message_bank_queue_storage.h"
#include "game/audio/runtime/audio_runtime_session.h"
#include "core/hook.h"
#include "game/audio/banks/message_bank_channel_state.h"
#include "game/audio/banks/message_bank_storage.h"
#include "game/audio/banks/message_bank_entry_walk.h"
#include "game/audio/queues/channel_queue.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
using channel_state::ChannelStorage;
void RecordProgress(unsigned channel, unsigned scratch) {
    auto& progress = message_bank_queue::PendingPairs()[channel];
    const unsigned short previous = progress.Key();
    if (static_cast<unsigned short>(scratch) != previous) {
        progress.word = scratch;
        progress.repeats = 1;
    } else {
        progress.repeats = progress.repeats + 1u;
    }
}

unsigned PublishWorkingChannel(ChannelStorage* state, unsigned channel) {
    unsigned* const seed = state->indices;
    unsigned scratch = *static_cast<volatile unsigned*>(seed);
    const unsigned selected = state->selected;
    void* const firstHandle = state->descriptor;
    AudioRuntimeSession::ForwardEntries(&scratch, firstHandle, selected, seed);

    // Each publication stage rereads its arguments after the preceding callback.
    void* const notifyHandle = state->descriptor;
    void* const notifyRecord = state->shape;
    MessageBankEntryWalk::Notify(notifyRecord, &scratch, notifyHandle);

    void* const publishRecord = state->shape;
    void* const publishHandle = state->descriptor;
    MessageBankStorage::PublishEntries(publishHandle, publishRecord, &scratch);

    void* const resultRecord = state->shape;
    const unsigned answer = static_cast<const volatile unsigned char*>(resultRecord)[2] >> 2;
    const unsigned finalScratch = *static_cast<volatile unsigned*>(&scratch);
    RecordProgress(channel, finalScratch);
    return answer;
}
} // namespace

unsigned AudioRuntimeSession::UpdateChannel(unsigned channel) {
    unsigned answer = 0;
    if (channel < channel_state::kChannelCount) {
        auto* const state = channel_state::ChannelAt(channel);
        if (state->active != 0) answer = PublishWorkingChannel(state, channel);
    }
    // The existing retirement also runs for inactive and out-of-range channels.
    MessageBankStorage::ClearChannel(channel);
    return answer;
}

unsigned AudioRuntimeSession::ServiceChannel(unsigned channel) {
    auto* const guard = reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009C29EC));
    unsigned answer = 0;
    if (*guard == 0) {
        *guard = 1;
        if (MessageBankStorage::ChannelActive(channel) != 0 || AudioChannelQueue::Drain(channel) != 0)
            answer = UpdateChannel(channel);
    }
    // Native reentry disarms the flag even when this invocation found it busy.
    *guard = *guard & 0u;
    return answer;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00834169, nfs::audio::AudioRuntimeSession::UpdateChannel);
NFS_DIAGNOSTIC_CODE(0x00834169, nfs::audio::AudioRuntimeSession::UpdateChannel);
NFS_BIND_CODE(0x008325c8, nfs::audio::AudioRuntimeSession::ServiceChannel);
NFS_DIAGNOSTIC_CODE(0x008325c8, nfs::audio::AudioRuntimeSession::ServiceChannel);
