#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/file/archives/chunk_clear_gate.h"
#include "game/runtime/original_data/objects.h"
#include "game/world/roads/trackstreamer.h"
#include "core/hook.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/containers/ordered_tree_cursor.h"
#include "game/nis/nisactivity.h"
#include "game/anim/legacy/canimplayer.h"
#include "game/audio/nis/nis_rev_manager.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::nis {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void** Table(void* object) { return *reinterpret_cast<void** volatile*>(object); }
template<class Fn> Fn* Entry(void** table, unsigned offset) { return reinterpret_cast<Fn*>(reinterpret_cast<void* volatile*>(table)[offset / 4]); }
using Call = void NFS_THISCALL(void*);
using QueryByte = unsigned char NFS_THISCALL(void*);
using BeginSound = void NFS_THISCALL(void*, unsigned, unsigned, void*);
using FindFace = unsigned char NFS_THISCALL(void*, void**);
using Plain = void();
struct __attribute__((may_alias)) Speech { unsigned char unknown00[0xd8]; void* volatile queue; };
anim::CAnimPlayer* AnimationPlayer() { return (&::nfs::anim::WorldAnimationPlayer()); }
bool Loaded(NISActivity& activity) { return AnimationPlayer()->IsSceneLoaded(activity.loadedScene); }
void SetSound(unsigned state, unsigned name) {
    audio::SoundChannelFlags::Apply(1u, static_cast<int>(state), reinterpret_cast<const void*>(name));
}
}  // namespace

// The progress callback publishes the result in its second stack word.
unsigned RecordSoundProgress(unsigned, unsigned result) {
    *reinterpret_cast<volatile unsigned*>(NFS_AT(data_00901B24)) = result;
    return result;
}

void NISActivity::UpdatePreloading() {
    if (loadedScene != 0) {
        const int mode = kind;
        // Native spills self, then overwrites only its low byte with the flag.
        unsigned exclusive = reinterpret_cast<unsigned>(this);
        *reinterpret_cast<unsigned char*>(&exclusive) = mode == 1 ? 1 : 0;
        if (mode == 1) ::nfs::file::ChunkClearMaskLowByte() = 0;
        const unsigned track = cameraTrack;
        const unsigned scene = loadedScene;
        if (AnimationPlayer()->Load(scene, track, exclusive)) {
            const unsigned nextTrack = cameraTrack;
            const unsigned nextScene = loadedScene;
            void* const sound = NFS_OBJ(bss_00911FA8, .field_00);
            CodeAt<BeginSound>(0x004b8d10u)(sound, nextScene, nextTrack,
                reinterpret_cast<void*>(&RecordSoundProgress));
            void* const listener = ::nfs::audio::CurrentNISRevManager();
            if (listener != nullptr) ::nfs::audio::OpenNISRevs_4b4470(listener, loadedScene);
            sceneState = 2;
            return;
        }
    }
    sceneState = 7;
}

void NISActivity::UpdateLoading() {
    void* const face = &firstInterface;
    Entry<Call>(Table(face), 0x18)(face);
    const unsigned ticks = useCachedStartPosition + 1u;
    const unsigned requestedScene = loadedScene;
    useCachedStartPosition = ticks;
    if (AnimationPlayer()->IsSceneLoaded(requestedScene) &&
        CodeAt<QueryByte>(0x007303d0u)(&::nfs::world::TrackStreamer::Current()) == 0 &&
        suppressPlayback == 0 && animation == nullptr) {
        const unsigned mode = static_cast<unsigned>(kind);
        const unsigned track = cameraTrack;
        const unsigned requested = loadedScene;
        const unsigned handle = AnimationPlayer()->CreateAndPlay(requested, track, mode, 0u);
        animationHandle = handle;
        void* const scene = AnimationPlayer()->FindAnimScene(handle);
        animation = scene;
        Entry<Call>(Table(scene), 0x14)(scene);
    }
    const unsigned char readySound = CodeAt<QueryByte>(0x004b8d50u)(NFS_OBJ(bss_00911FA8, .field_00));
    if (!Loaded(*this) || !AreCarsReady() ||
        animation == nullptr || readySound == 0) return;
    const int mode = kind;
    bool waiting = false;
    if (mode == 1 && NFS_OBJ(iceManagerStorage, .field_28) <= 0) {
        const int clock = Global<volatile int>(NFS_AT(publishedWallClockTicks));
        const float scale = Global<volatile float>(NFS_AT(sharedQuarterMillisecond));
        const long double scaled = static_cast<long double>(clock) * scale;
        const float origin = Global<volatile float>(NFS_AT(earlySharedFloatTwo));
        waiting = !(scaled - origin > loadAfterTime);
    }
    if (!waiting) {
        sceneState = 3;
        if (mode != 4) {
            if (unknown3e6 != 0) {
                SetSound(7u, NFS_AT(rdata_008B0784));
            } else {
                const unsigned char quiet = unknown3e5;
                if (quiet == 0 && mode != 0) {
                    if (mode == 1) SetSound(0xau, NFS_AT(rdata_008B0774));
                } else if (unknown3e7 != 0) {
                    SetSound(9u, NFS_AT(rdata_008B0764));
                } else if (quiet != 0) {
                    SetSound(6u, NFS_AT(rdata_008B0754));
                } else {
                    SetSound(7u, NFS_AT(rdata_008B0744));
                }
            }
        }
    }
    if (kind == 1) {
        CodeAt<Plain>(0x0070e570u)();
        auto* const speech = static_cast<Speech*>(Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI())));
        if (speech != nullptr) CodeAt<Call>(0x00717110u)(speech->queue);
    }
    if (kind != 0) return;
    auto* const initialHead = cars.head;
    NISCarNode* node = initialHead->left;
    if (node != initialHead) do {
        auto* const cell = node->cell;
        if (cell != nullptr) {
            void* const held = cell->held;
            if (held != nullptr) {
                void* found;
                if (CodeAt<FindFace>(0x0040e1e0u)(held, &found) != 0) {
                    Entry<Call>(Table(found), 0x10)(found);
                }
            }
        }
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&node)->Next(
            ::nfs::containers::OrderedTreeNilByte::Byte15);
    } while (node != cars.head);
}

void NISActivity::UpdateLoadingState() {
    const int state = static_cast<int>(sceneState);
    if (state == 1) UpdatePreloading();
    else if (state > 1 && state <= 3) UpdateLoading();
}
}  // namespace nfs::nis

NFS_BIND_CODE(0x006ea690, nfs::nis::RecordSoundProgress);
NFS_DIAGNOSTIC_CODE(0x006ea690, nfs::nis::RecordSoundProgress);
