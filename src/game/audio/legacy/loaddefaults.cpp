#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/class_00899808.h"
#include "game/audio/effects/sound_channel_limit_storage.h"

// LoadDefaults, zEAXSound2.obj.

namespace nfs::audio {

// 0x004DDDE0. Fifteen words at +0x0C cleared and then written over from the
// block at 0x00911EE4 -- the clearing buys nothing and the original does it
// anyway. Both runs are `rep`, so both are written here in the word form.
void NFS_THISCALL LoadDefaults_4ddde0(void* self) {
    auto* const obj = static_cast<::nfs::audio::Class_00899808*>(self);
    void* const block = obj->field_c;
    ::nfs::ZeroWordsBlock(block, kSoundChannelLimitCount);
    ::nfs::CopyWords(block, SoundChannelLimitWords(), kSoundChannelLimitCount);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ddde0, nfs::audio::LoadDefaults_4ddde0);
NFS_DIAGNOSTIC_CODE(0x004ddde0, nfs::audio::LoadDefaults_4ddde0);
