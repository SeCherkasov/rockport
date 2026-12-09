#include "game/audio/voices/sound_voice_slot.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "game/audio/streams/stream_manager.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/allocation/heap.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
char* Copy(char* destination, const char* source);
char* Concat(char* destination, const char* head, const char* tail);
}

namespace nfs::audio {
int Start_81c4b0(int handle, int first, int second, int third);

namespace {
using RawWord __attribute__((may_alias)) = unsigned;

RawWord volatile& RequestSlot(SoundStreamChannel* owner, unsigned index) {
    const unsigned address = reinterpret_cast<unsigned>(owner) +
        offsetof(SoundStreamChannel, requestTags) + index * 4u;
    return *reinterpret_cast<RawWord volatile*>(address);
}
}  // namespace

void NFS_THISCALL SetStreamChannelControlFlag(SoundStreamChannel* channel) {
    channel->nativeControlFlag = 1;
}

void NFS_THISCALL ClearStreamChannelControlFlag(SoundStreamChannel* channel) {
    channel->nativeControlFlag = 0;
}

void SoundStreamChannel::Initialize() {
    auto* const fields = static_cast<volatile SoundStreamChannel*>(this);
    fields->stream.handle = -1;
    fields->stream.unk_00 = 0;
    fields->vtable = NFS_AT(rdata_00897494);
}

void SoundStreamChannel::InitializeParams(SoundStreamManager* owner) {
    auto* const fields = static_cast<volatile SoundStreamChannel*>(this);
    fields->manager = owner;
    fields->requestMark = -1;
    fields->slot = -1;
    for (unsigned index = 0; index != 16; ++index) {
        fields->requestTags[index] = -1;
        fields->requestWords[index] = 0;
    }
    fields->requestIndex = 0;
    fields->unk_44 = 0;
    const char* const empty = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    char* const first = nameStorage;
    str::Concat(first, empty, empty);
    fields->name = first;
    char* const second = requestStorage;
    str::Concat(second, empty, empty);
    fields->request = second;
    fields->requestState = 0;
    fields->requestTag = 0;
    fields->flag = 0;
}

int SoundStreamChannel::InitializeBuffer(unsigned first, unsigned second,
                                        unsigned third, int index) {
    const int opened = stream.Create(first, second, third);
    auto* const fields = static_cast<volatile SoundStreamChannel*>(this);
    if (opened < 0) {
        fields->requestMark = -1;
        fields->slot = -1;
        return opened;
    }
    fields->requestMark = 0;
    fields->slot = index;
    SoundStreamManager* const owner = fields->manager;
    owner->ClaimChannel(this, static_cast<unsigned>(index));
    return opened;
}

void SoundStreamChannel::StoreRequest(const char* text, int tag) {
    auto* const fields = static_cast<volatile SoundStreamChannel*>(this);
    fields->requestState = 0;
    str::Copy(requestStorage, text);
    fields->requestTag = static_cast<unsigned>(tag);
}

void SoundStreamChannel::PushRequest() {
    auto* const fields = static_cast<volatile SoundStreamChannel*>(this);
    if (__builtin_bit_cast(int, fields->requestIndex) >= fields->requestLimit) {
        fields->requestIndex = 0;
    }
    const unsigned index = fields->requestIndex;
    const unsigned tag = fields->requestTag;
    RequestSlot(this, index) = tag;
    fields->requestIndex = fields->requestIndex + 1u;
    fields->requestMark = 1;
}

void SoundStreamChannel::ClearRequests() {
    auto* const fields = static_cast<volatile SoundStreamChannel*>(this);
    if (__builtin_bit_cast(int, fields->requestIndex) <= 0) {
        return;
    }
    for (;;) {
        const unsigned index = fields->requestIndex;
        RequestSlot(this, index) = 0xffffffffu;
        // Unchecked native slots may overlap the index itself.
        const unsigned next = fields->requestIndex - 1u;
        fields->requestIndex = next;
        if (__builtin_bit_cast(int, next) <= 0) {
            return;
        }
    }
}

int SoundStreamChannel::AddRequest(const char* text, unsigned tag, unsigned third) {
    auto* const fields = static_cast<volatile SoundStreamChannel*>(this);
    fields->requestState = 0;
    str::Copy(requestStorage, text);
    char* const queued = fields->request;
    fields->requestTag = tag;
    const int handle = fields->stream.handle;
    return Start_81c4b0(handle, __builtin_bit_cast(int, third),
                       reinterpret_cast<int>(queued), __builtin_bit_cast(int, tag));
}

int SoundStreamChannel::Restart(const char* text, unsigned tag) {
    auto* const fields = static_cast<volatile SoundStreamChannel*>(this);
    fields->requestState = 0;
    str::Copy(requestStorage, text);
    fields->requestTag = tag;
    if (stream.IsPlaying()) {
        SoundVoiceSlot::Release(fields->stream.handle);
    }
    Start_81c4b0(fields->stream.handle, 0, reinterpret_cast<int>(text),
                 __builtin_bit_cast(int, tag));
    return 0;
}

void* SoundStreamChannel::ReadStatus(void* output) const {
    return stream.ReadStatus(output);
}

void SoundStreamChannel::Destroy() {
    static_cast<volatile SoundStreamChannel*>(this)->vtable = NFS_AT(rdata_00897494);
    struct Lifetime {
        SoundStreamChannel* owner;
        volatile bool pending;
        int handle;
    } lifetime{this, true, 0};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& lifetime = *static_cast<Lifetime*>(payload);
            lifetime.owner->stream.CloseStream();
            auto* const fields =
                static_cast<volatile SoundStreamChannel*>(lifetime.owner);
            lifetime.handle = fields->stream.handle;
            lifetime.pending = false;
        },
        [](void* payload) {
            auto& lifetime = *static_cast<Lifetime*>(payload);
            if (lifetime.pending) {
                lifetime.pending = false;
                lifetime.owner->stream.Destroy();
            }
        }, &lifetime);
    // The completed member credit ends before this second close and free.
    if (lifetime.handle >= 0) {
        stream.CloseStream();
        void* const allocation = static_cast<volatile SoundStreamChannel*>(this)->stream.buffer;
        if (allocation != nullptr) {
            memory::HeapFree(allocation);
        }
    }
}

SoundStreamChannel* NFS_THISCALL SoundStreamChannel::Delete(SoundStreamChannel* self, unsigned flags) {
    self->Destroy();
    if ((flags & 1u) != 0) {
        memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b20c0, nfs::audio::SetStreamChannelControlFlag);
NFS_DIAGNOSTIC_CODE(0x004b20c0, nfs::audio::SetStreamChannelControlFlag);
NFS_BIND_CODE(0x004b20d0, nfs::audio::ClearStreamChannelControlFlag);
NFS_DIAGNOSTIC_CODE(0x004b20d0, nfs::audio::ClearStreamChannelControlFlag);

NFS_BIND_CODE(0x004c7f10, nfs::audio::SoundStreamChannel::Delete);
NFS_DIAGNOSTIC_CODE(0x004c7f10, nfs::audio::SoundStreamChannel::Delete);
