#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/world/roads/trackstreamer.h"
#include "game/audio/streams/stream_voice_status.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "game/audio/streams/stream_manager.h"
#include "game/memory/allocation/heap.h"
#include "core/opaque.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

namespace {
using Pointer __attribute__((may_alias)) = void*;

Pointer volatile& RawSlot(const SoundStreamManager* owner, unsigned index) {
    const unsigned address = reinterpret_cast<unsigned>(owner) +
        offsetof(SoundStreamManager, streams) + index * 4u;
    return *reinterpret_cast<Pointer volatile*>(address);
}

template <class Fn>
Fn* VirtualAt(void* object, unsigned offset) {
    auto* const table = *static_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}
}  // namespace

void SoundStreamManager::Initialize() {
    auto* const owner = static_cast<volatile SoundStreamManager*>(this);
    owner->vtable = NFS_AT(rdata_00896AD4, 0x14);
    owner->unk_08 = 0;
    owner->unk_0c = 0;
    owner->requestedMode = 0;
    owner->appliedMode = 0;
    owner->unk_04 = 0;
    owner->streams[0] = nullptr;
    owner->streams[1] = nullptr;
    owner->streams[2] = nullptr;
    owner->streams[3] = nullptr;
}

void SoundStreamManager::Destroy() {
    static_cast<volatile SoundStreamManager*>(this)->vtable =
        NFS_AT(rdata_00896AD4, 0x14);
    struct Lifetime {
        SoundStreamManager* owner;
        volatile bool pending;
    } lifetime{this, true};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& lifetime = *static_cast<Lifetime*>(payload);
            auto* const owner = static_cast<volatile SoundStreamManager*>(lifetime.owner);
            for (unsigned index = 0; index != 4; ++index) {
                void* const channel = owner->streams[index];
                if (channel != nullptr) {
                    VirtualAt<void NFS_THISCALL(void*, int)>(channel, 0)(channel, 1);
                    owner->streams[index] = nullptr;
                }
            }
            owner->vtable = NFS_AT(soundObjectBaseDispatch);
            lifetime.pending = false;
        },
        [](void* payload) {
            auto& lifetime = *static_cast<Lifetime*>(payload);
            if (lifetime.pending) {
                lifetime.pending = false;
                // Native 0x0086B460 restores only the base table on unwind.
                static_cast<volatile SoundStreamManager*>(lifetime.owner)->vtable =
                    NFS_AT(soundObjectBaseDispatch);
            }
        }, &lifetime);
}

SoundStreamManager* NFS_THISCALL SoundStreamManager::Delete(SoundStreamManager* self, unsigned flags) {
    self->Destroy();
    if ((flags & 1u) != 0 && Opaque(self) != nullptr) {
        memory::HeapFree(self);
    }
    return self;
}

void* SoundStreamManager::Channel(int index) const {
    if (index >= 4) {
        return nullptr;
    }
    // The native signed upper check permits negative indices.
    return RawSlot(this, static_cast<unsigned>(index));
}

void SoundStreamManager::ClaimChannel(void* value, unsigned index) {
    void* volatile& slot = RawSlot(this, index);
    if (slot == nullptr) {
        slot = value;
    }
}

void SoundStreamManager::SetChannelMode(unsigned modeWord) {
    const unsigned char mode = static_cast<unsigned char>(modeWord);
    auto* const owner = static_cast<volatile SoundStreamManager*>(this);
    if (mode == 1) {
        for (unsigned index = 0; index != 4; ++index) {
            void* const channel = owner->streams[index];
            if (channel != nullptr) {
                VirtualAt<void NFS_THISCALL(void*)>(channel, 8)(channel);
            }
        }
    } else {
        for (unsigned index = 0; index != 4; ++index) {
            void* const channel = owner->streams[index];
            if (channel != nullptr) {
                VirtualAt<void NFS_THISCALL(void*)>(channel, 0xc)(channel);
            }
        }
    }
    owner->appliedMode = mode;
}

void SoundStreamManager::PollStreams() {
    const unsigned char mode =
        (*OpaqueAt<volatile unsigned>(NFS_AT(carLoaderStorage, 0x14)) != 0 ||
         *Opaque(static_cast<volatile unsigned*>(&::nfs::world::TrackStreamer::Current().field_188)) != 0) ? 1 : 0;
    auto* const owner = static_cast<volatile SoundStreamManager*>(this);
    // Native 0x004C7EC6 reads +0x11 before the +0x10 publication.
    const unsigned char previous = owner->appliedMode;
    owner->requestedMode = mode;
    if (mode != previous) {
        SetChannelMode(mode);
    }
    if (owner->requestedMode == 0) {
        return;
    }
    for (;;) {
        void* const channel = owner->streams[0];
        if (channel == nullptr) {
            continue;
        }
        unsigned status[3];
        ::nfs::audio::AudioLibraryMutex::Enter();
        const int handle = static_cast<volatile SoundStreamChannel*>(channel)->stream.handle;
        StreamVoiceStatus::Query(handle, status);
        ::nfs::audio::AudioLibraryMutex::Leave();
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004baa40, nfs::audio::SoundStreamManager::Delete);
NFS_DIAGNOSTIC_CODE(0x004baa40, nfs::audio::SoundStreamManager::Delete);
