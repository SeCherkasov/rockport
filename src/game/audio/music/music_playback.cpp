#include "game/audio/music/music_playback.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/audio/device/sound_effect_box.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {

// Keep the existing label access path; these are independently published
// globals, not a newly inferred aggregate or array overlay.
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* volatile& FirstPlayer() { return NFS_OBJ(bss_00914290); }
void* volatile& SecondPlayer() { return NFS_OBJ(bss_00914294); }
void* volatile& TrackWorkspace() { return NFS_OBJ(bss_0091432C); }

void ReleasePlayer(void* volatile& published) {
    void* const player = published;
    if (player != nullptr) {
        SoundEffectBox::Release(player);
        // Release can change shared state. Clear the publication afterwards.
        published = nullptr;
    }
}

void ClearTrackBindings() {
    static_cast<volatile unsigned&>(NFS_OBJ(bss_00914260)) = 0;
    static_cast<volatile unsigned&>(NFS_OBJ(bss_00914264)) = 0;
    static_cast<volatile unsigned&>(NFS_OBJ(bss_00914268)) = 0;
    static_cast<volatile unsigned&>(NFS_OBJ(bss_0091426C)) = 0;
    static_cast<volatile unsigned&>(NFS_OBJ(bss_00914270)) = 0;
    static_cast<volatile unsigned&>(NFS_OBJ(bss_00914274)) = 0;
    static_cast<volatile unsigned&>(NFS_OBJ(bss_00914278)) = 0;
    static_cast<volatile unsigned&>(NFS_OBJ(bss_0091427C)) = 0;
    static_cast<volatile unsigned&>(NFS_OBJ(bss_00914280)) = 0;
    static_cast<volatile unsigned&>(NFS_OBJ(bss_00914284)) = 0;
    static_cast<volatile unsigned&>(NFS_OBJ(bss_00914288)) = 0;
    static_cast<volatile unsigned&>(NFS_OBJ(bss_0091428C)) = 0;
}

void ReleaseTrackWorkspace() {
    // Read only after both players and every track binding have retired.
    void* const block = TrackWorkspace();
    if (block != nullptr) {
        AudioFree(kPool, block);
        TrackWorkspace() = nullptr;
    }
}

}  // namespace

void MusicPlayback::Shutdown() {
    ReleasePlayer(FirstPlayer());
    ReleasePlayer(SecondPlayer());
    ClearTrackBindings();
    ReleaseTrackWorkspace();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004dec30, nfs::audio::MusicPlayback::Shutdown);
NFS_DIAGNOSTIC_CODE(0x004dec30, nfs::audio::MusicPlayback::Shutdown);
