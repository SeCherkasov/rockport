#include "game/audio/original_data/misc_sound_name.h"
#include "game/memory/runtime_memory.h"
#include "game/audio/effects/common_sound.h"
#include "core/original.h"
#include "game/message/events/hermes_handler.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs {
unsigned HashString(const char* text);
}

namespace nfs::audio {
namespace {
using BindHandler = unsigned(void* object, unsigned callback, unsigned key,
                             unsigned port);

void RemoveSubscription(void* subscription) {
    if (subscription != nullptr) {
        message::Unsubscribe(reinterpret_cast<unsigned>(subscription));
    }
}
}  // namespace

CommonSound* CommonSound::Initialize() {
    auto& sound = *static_cast<volatile CommonSound*>(this);
    sound.vtable = NFS_AT_INT(rdata_00896A14);
    const unsigned key = HashString(
        reinterpret_cast<const char*>(NFS_AT_INT(miscSoundName)));
    sound.subscription = reinterpret_cast<void*>(
        CodeAt<BindHandler>(0x004c0be0u)(
            this, CodeAddress(0x004b9810u), key, 0));
    sound.source = nullptr;
    sound.radarVoice = nullptr;
    return this;
}

void CommonSound::Destroy() {
    auto& sound = *static_cast<volatile CommonSound*>(this);
    sound.vtable = NFS_AT_INT(rdata_00896A14);
    RemoveSubscription(sound.subscription);
}

CommonSound* CommonSound::Delete(unsigned flags) {
    auto& sound = *static_cast<volatile CommonSound*>(this);
    // The deleting entry captures the subscription before restoring the table.
    void* const held = sound.subscription;
    sound.vtable = NFS_AT_INT(rdata_00896A14);
    RemoveSubscription(held);
    if ((flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(this);
    }
    return this;
}

void CommonSound::AttachSource(void* value, unsigned kind) {
    if (kind == 7) {
        static_cast<volatile CommonSound*>(this)->source = value;
    }
}

void CommonSound::Start() {}
void CommonSound::StopToken(unsigned) {}
int CommonSound::Status(unsigned) { return 0; }

}  // namespace nfs::audio
