#include "game/audio/streams/stream_manager.h"
#include "game/memory/runtime_memory.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
SoundStreamChannel* AllocateChannel() {
    auto* const channel = static_cast<SoundStreamChannel*>(
        ::nfs::memory::runtime::Allocate(0x174u));
    if (channel != nullptr) {
        channel->Initialize();
    }
    return channel;
}

SoundStreamBuffer* BufferStorage(SoundStreamChannel* channel) {
    const unsigned address = reinterpret_cast<unsigned>(Opaque(channel)) + 4u;
    return reinterpret_cast<SoundStreamBuffer*>(address);
}
}  // namespace

void SoundStreamManager::BuildBuffers(int mode) {
    auto* const owner = static_cast<volatile SoundStreamManager*>(this);
    *OpaqueAt<void* volatile>(NFS_AT(bss_009120E4)) = this;

    if (mode != 3) {
        SoundStreamChannel* const allocation = AllocateChannel();
        owner->streams[0] = allocation;
        // Publication and the null-allocation path precede this provider call.
        allocation->InitializeParams(this);
        auto* const channel = static_cast<SoundStreamChannel*>(owner->streams[0]);
        auto* const fields = static_cast<volatile SoundStreamChannel*>(channel);
        const int opened = BufferStorage(channel)->Create(0x10, 0x20, 0x10000);
        if (opened < 0) {
            fields->requestMark = -1;
            fields->slot = -1;
        } else {
            auto* const holder = static_cast<volatile SoundStreamManager*>(fields->manager);
            fields->requestMark = 0;
            fields->slot = 0;
            if (holder->streams[0] == nullptr) {
                holder->streams[0] = channel;
            }
        }
    }

    {
        SoundStreamChannel* const allocation = AllocateChannel();
        owner->streams[1] = allocation;
        allocation->InitializeParams(this);
        // Native 0x004C7DC5 loads the count before its fresh slot read.
        const unsigned sizeWord =
            (*OpaqueAt<volatile unsigned>(NFS_AT(bss_009120DC)) + 5u) << 15;
        auto* const channel = static_cast<SoundStreamChannel*>(owner->streams[1]);
        auto* const fields = static_cast<volatile SoundStreamChannel*>(channel);
        const int opened = BufferStorage(channel)->Create(8, 0x20, sizeWord);
        if (opened < 0) {
            fields->requestMark = -1;
            fields->slot = -1;
        } else {
            fields->slot = 1;
            fields->requestMark = 0;
            auto* const holder = static_cast<volatile SoundStreamManager*>(fields->manager);
            if (holder->streams[1] == nullptr) {
                holder->streams[1] = channel;
            }
        }
    }

    {
        SoundStreamChannel* const allocation = AllocateChannel();
        owner->streams[2] = allocation;
        allocation->InitializeParams(this);
        // Native 0x004C7E4F has the same count-before-slot ordering.
        const unsigned sizeWord =
            (*OpaqueAt<volatile unsigned>(NFS_AT(bss_009120E0)) + 4u) << 15;
        auto* const channel = static_cast<SoundStreamChannel*>(owner->streams[2]);
        auto* const fields = static_cast<volatile SoundStreamChannel*>(channel);
        const int opened = BufferStorage(channel)->Create(8, 0x20, sizeWord);
        if (opened < 0) {
            fields->requestMark = -1;
            fields->slot = -1;
        } else {
            fields->slot = 2;
            fields->requestMark = 0;
            auto* const holder = static_cast<volatile SoundStreamManager*>(fields->manager);
            if (holder->streams[2] == nullptr) {
                holder->streams[2] = channel;
            }
        }
    }
}

}  // namespace nfs::audio
