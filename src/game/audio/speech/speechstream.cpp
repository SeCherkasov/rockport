#include "game/audio/streams/sound_stream_channel.h"
#include "core/hook.h"
#include "core/original.h"

// Members of a speech object forwarding to the stream it keeps at +0x2C:
// the stream's locked flag setters (audio/streamleaves.cpp, LockedSet) on
// the part at stream + 4.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

int NFS_THISCALL SetStreamFlags_6ff7d0(void* self) {
    return reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(At<unsigned char*>(self, 0x2c) + 0x4)->SetFlags0();
}

int NFS_THISCALL SetStreamFlags_6ff7e0(void* self) {
    return reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(At<unsigned char*>(self, 0x2c) + 0x4)->SetFlags1000();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x006ff7d0, nfs::audio::SetStreamFlags_6ff7d0);
NFS_DIAGNOSTIC_CODE(0x006ff7d0, nfs::audio::SetStreamFlags_6ff7d0);
NFS_BIND_CODE(0x006ff7e0, nfs::audio::SetStreamFlags_6ff7e0);
NFS_DIAGNOSTIC_CODE(0x006ff7e0, nfs::audio::SetStreamFlags_6ff7e0);
