#include "game/audio/streams/stream_manager.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
void* NFS_THISCALL Construct_4b1e20(void* self) {
    static_cast<SoundStreamManager*>(self)->Initialize();
    return self;
}

void NFS_THISCALL Destroy_4b1e50(void* self) {
    static_cast<SoundStreamManager*>(self)->Destroy();
}

void* NFS_THISCALL SlotAt_4b1ec0(void* self, int index) {
    return static_cast<SoundStreamManager*>(self)->Channel(index);
}

void NFS_THISCALL StoreIfEmpty_4b1f40(void* self, void* value, unsigned index) {
    static_cast<SoundStreamManager*>(self)->ClaimChannel(value, index);
}

void NFS_THISCALL BuildAudioBuffers_4c7d20(void* self, int mode) {
    static_cast<SoundStreamManager*>(self)->BuildBuffers(mode);
}

void NFS_THISCALL PollStream_4c7ea0(void* self) {
    static_cast<SoundStreamManager*>(self)->PollStreams();
}
}  // namespace nfs::audio

namespace nfs::sweep24 {
void NFS_THISCALL SwitchFourSlots_4b1ee0(void* self, int mode) {
    static_cast<audio::SoundStreamManager*>(self)->SetChannelMode(static_cast<unsigned>(mode));
}
}  // namespace nfs::sweep24

NFS_BIND_CODE(0x004b1e20, nfs::audio::Construct_4b1e20);
NFS_DIAGNOSTIC_CODE(0x004b1e20, nfs::audio::Construct_4b1e20);
NFS_BIND_CODE(0x004b1e50, nfs::audio::Destroy_4b1e50);
NFS_DIAGNOSTIC_CODE(0x004b1e50, nfs::audio::Destroy_4b1e50);
NFS_BIND_CODE(0x004b1ec0, nfs::audio::SlotAt_4b1ec0);
NFS_DIAGNOSTIC_CODE(0x004b1ec0, nfs::audio::SlotAt_4b1ec0);
NFS_BIND_CODE(0x004b1f40, nfs::audio::StoreIfEmpty_4b1f40);
NFS_DIAGNOSTIC_CODE(0x004b1f40, nfs::audio::StoreIfEmpty_4b1f40);
NFS_BIND_CODE(0x004b1ee0, nfs::sweep24::SwitchFourSlots_4b1ee0);
NFS_DIAGNOSTIC_CODE(0x004b1ee0, nfs::sweep24::SwitchFourSlots_4b1ee0);
NFS_BIND_CODE(0x004c7d20, nfs::audio::BuildAudioBuffers_4c7d20);
NFS_DIAGNOSTIC_CODE(0x004c7d20, nfs::audio::BuildAudioBuffers_4c7d20);
NFS_BIND_CODE(0x004c7ea0, nfs::audio::PollStream_4c7ea0);
NFS_DIAGNOSTIC_CODE(0x004c7ea0, nfs::audio::PollStream_4c7ea0);
