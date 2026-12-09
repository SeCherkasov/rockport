#include "game/audio/state/sound_dispatch_tables.h"
#include "game/memory/runtime_memory.h"
#include "game/audio/vehicle/road_noise_voice.h"
#include "game/audio/vehicle/road_noise_construction.h"
#include "game/audio/legacy/audiomem.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/vehicle/road_noise_sound.h"

namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void* self);

int RegisterUnderMutex(void* fn);

}  // namespace nfs::audio

namespace nfs::audio {
void NFS_THISCALL Destroy_4b0e30(void* self);
}  // namespace nfs::audio

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class Fn>
inline Fn* Vt(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}

}  // namespace

void RoadNoiseSound::ReleaseChannels() {
    auto& sound = *static_cast<volatile RoadNoiseSound*>(this);
    for (unsigned side = 0; side != 2; ++side) {
        void* textureVoice = sound.textureVoices[side];
        if (textureVoice != nullptr) {
            void* const head = road_noise_detail::VoiceAt(textureVoice).handle;
            if (head != nullptr) {
                Guarded_831782(head);
            }
            RegisterUnderMutex(textureVoice);
        }

        void* surfaceVoice = sound.surfaceVoices[side];
        sound.textureVoices[side] = nullptr;
        if (surfaceVoice != nullptr) {
            void* const head = road_noise_detail::VoiceAt(surfaceVoice).handle;
            if (head != nullptr) {
                Guarded_831782(head);
            }
            RegisterUnderMutex(surfaceVoice);
        }

        void* loop = sound.surfaceLoops[side];
        sound.surfaceVoices[side] = nullptr;
        if (loop != nullptr) {
            Destroy_4b0e30(loop);
            ::nfs::memory::runtime::Release(loop);
        }

        void* transitionVoice = sound.transitionVoices[side];
        sound.surfaceLoops[side] = nullptr;
        if (transitionVoice != nullptr) {
            void* const head = road_noise_detail::VoiceAt(transitionVoice).handle;
            if (head != nullptr) {
                Guarded_831782(head);
            }
            RegisterUnderMutex(transitionVoice);
        }

        void* stitch = sound.transitionStitches[side];
        sound.transitionVoices[side] = nullptr;
        if (stitch != nullptr) {
            Vt<void NFS_THISCALL(void*, int)>(stitch, 0x00)(stitch, 1);
        }
        sound.transitionStitches[side] = nullptr;
    }
}

}  // namespace nfs::audio

namespace nfs::audio::road_noise_detail {
int FreeLibraryNode(void* allocation) { return RegisterUnderMutex(allocation); }
void FreeLoopAllocation(void* allocation) {
    // Native placement-delete action 86ca40; only the first word is read.
    ::nfs::memory::runtime::Release(allocation);
}
}
namespace nfs::audio {
namespace {
struct RoadDestruction { RoadNoiseSound* sound; volatile bool basePending; };
void DestroyRoadMembers(void* payload) {
    auto& work = *static_cast<RoadDestruction*>(payload);
    work.sound->ReleaseChannels();
    work.basePending = false;
    work.sound->base.Destroy();
}
void UnwindRoadMembers(void* payload) {
    auto& work = *static_cast<RoadDestruction*>(payload);
    if (work.basePending) {
        work.basePending = false;
        work.sound->base.Destroy();
    }
}
}
void RoadNoiseSound::Destroy() {
    static_cast<volatile RoadNoiseSound*>(this)->base.vtable = static_cast<int>(::nfs::audio::kRoadNoiseDispatch.Address());
    RoadDestruction work{this, true};
    platform::RunWithRuntimeCleanup(DestroyRoadMembers, UnwindRoadMembers, &work);
}
RoadNoiseSound* RoadNoiseSound::Delete(unsigned flags) {
    Destroy();
    if ((flags & 1u) != 0) { Free(this); }
    return this;
}
}
