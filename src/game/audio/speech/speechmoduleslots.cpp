#include "game/audio/streams/sound_stream_channel.h"
#include "game/audio/speech/speech_pending_queue.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL TearDown_70e6b0(void* self);
}  // namespace nfs::audio


// The speech module, zSpeech.obj: slots of the table at 0x008B24A8 (the
// 0x258-byte object whose deleting destructor is 0x0070F8D0). The pieces
// they reach sit in audio/: the teardown 0x0070E6B0
// (audio/listteardown70e.cpp), the pending drain 0x00711B90
// (speech/speech_pending_queue.cpp) and SndStrmWrapper::PurgeStream 0x004B2580
// (audio/streamleaves.cpp).

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

using Plain70e7f0Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x00712F20, 13 bytes. Slot 29: drains the pending records (0x00711B90,
// thiscall, bare `ret`) and answers 1; the stack word is not read.
// Thiscall, `ret 0x4`.
unsigned NFS_THISCALL Drain_712f20(void* self, unsigned) {
    SpeechPendingQueue::Drain(self);
    return 1u;
}

// 0x0070F4F0, 6 bytes. Slot 34: bit 0 of the flags at +0x28 (`and al,1`,
// the rest of eax left as it was; a full 0/1 word is a safe superset).
// Thiscall, `ret`.
unsigned NFS_THISCALL Flag0_70f4f0(void* self) {
    return At<unsigned char>(self, 0x28) & 1u;
}

// 0x0070E7F0, 22 bytes. Slot 36: purges the stream of the wrapper at +0x2C
// (its +0x4, 0x004B2580, thiscall, answer unread) and goes on to the
// teardown 0x0070E6B0 (thiscall, bare `ret`) as a tail jump.
// Thiscall, `ret`.
void NFS_THISCALL Purge_70e7f0(void* self) {
    unsigned char* const wrapper = At<unsigned char*>(self, 0x2c);
    reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(wrapper + 0x4)->Stop();
    ::nfs::Named<Plain70e7f0Fn>(&::nfs::audio::TearDown_70e6b0)(self);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070e7f0, nfs::audio::Purge_70e7f0);
NFS_DIAGNOSTIC_CODE(0x0070e7f0, nfs::audio::Purge_70e7f0);
NFS_BIND_CODE(0x0070f4f0, nfs::audio::Flag0_70f4f0);
NFS_DIAGNOSTIC_CODE(0x0070f4f0, nfs::audio::Flag0_70f4f0);
NFS_BIND_CODE(0x00712f20, nfs::audio::Drain_712f20);
NFS_DIAGNOSTIC_CODE(0x00712f20, nfs::audio::Drain_712f20);
