#include "game/audio/controllers/pathfinder_sound_controller.h"
#include "game/audio/state/audio_resource_names.h"
#include "game/audio/controllers/pathfinder_voice_table.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char* text); }
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void* message); }

namespace nfs::audio {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using SlotOfFn = int(void* owner, void* part);
using HashFn = unsigned(const char* text);
using BuildOneFn = void* NFS_THISCALL(void* message, int slot);
using BuildFourFn = void* NFS_THISCALL(void* message, int a, int b, int c, int slot);
using PostFn = void NFS_THISCALL(void* message);

// Both deliveries borrow one scratch block. No message or part is owned here.
struct PartUpdateNotification {
    PartUpdateNotification(void* owner, void* part, int slot)
        : owner(owner), part(part), slot(slot) {}
    void PostMessages();
    void RefreshWatchers();
    void* const owner;
    void* const part;
    const int slot;
    unsigned char message[0x20];
};

void PartUpdateNotification::PostMessages() {
    if (slot != -1) {
        const unsigned name = ::nfs::Named<HashFn>(&::nfs::HashString)(
            ::nfs::audio::resource_names::PartUpdate());
        void* const built =
            ::nfs::CodeAt<BuildOneFn>(0x004ae340u)(message, slot);
        At<unsigned>(built, 4) = name;
        ::nfs::Named<PostFn>(&::nfs::frontend::Hermes_Message_Deliver)(built);
    }

    const unsigned name = ::nfs::Named<HashFn>(&::nfs::HashString)(
        ::nfs::audio::resource_names::PartUpdate());
    void* const built =
        ::nfs::CodeAt<BuildFourFn>(0x00405da0u)(message, 0, 0, 0, slot);
    At<unsigned>(built, 4) = name;
    ::nfs::Named<PostFn>(&::nfs::frontend::Hermes_Message_Deliver)(built);

}

void PartUpdateNotification::RefreshWatchers() {
    for (unsigned i = 0; i != pathfinder_voices::kVoiceCount; ++i) {
        auto* const watcher = pathfinder_voices::Slot(i);
        if (watcher != nullptr && watcher->taggedChannel == reinterpret_cast<unsigned>(owner) &&
            (watcher->flags & 4) != 0) {
            watcher->currentPart = part;
        }
    }
}
} // namespace

// 4B6360: cdecl2/RET0. The native4 callback keeps one live scratch20 through
// both messages, then performs four separate fresh watcher-global reads.
__attribute__((force_align_arg_pointer))
void PathfinderSoundController::AnnouncePartUpdate(void* owner, void* part) {
    const int slot = ::nfs::CodeAt<SlotOfFn>(0x004b6310u)(owner, part);

    PartUpdateNotification notification(owner, part, slot);
    notification.PostMessages();
    notification.RefreshWatchers();
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004b6360, nfs::audio::PathfinderSoundController::AnnouncePartUpdate);
NFS_DIAGNOSTIC_CODE(0x004b6360, nfs::audio::PathfinderSoundController::AnnouncePartUpdate);
