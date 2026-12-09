#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/streams/stream_voice_status.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int VoiceState_81cb91(int handle, int* state);
}  // namespace nfs::audio



// Bodies of EA library unit 14 that have no file of their own yet.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007F8464, 76 bytes. Asks whether the voice behind +0x0C is idle:
// under the library lock (0x0081BCCB/0x0081BCD9) its slot words are read
// (0x0081CCAA) and, for the handle in the second, its state (0x0081CB91);
// either failing (negative) answers false, else state word +0x08 == 0.
// The two outputs share one 0x1C-byte frame as in the original (words
// 4..6 and 0..3). thiscall, `ret`; answers al.
using Enter7f8464Fn = int();
using Words7f8464Fn = int(int slot, int* out);
using State7f8464Fn = int(int handle, int* state);

bool NFS_THISCALL IsIdle_7f8464(void* self) {
    int frame[7];
    ::nfs::audio::AudioLibraryMutex::Enter();
    if (::nfs::audio::StreamVoiceStatus::Query(At<int>(self, 0xc),
                                           &frame[4]) < 0 ||
        ::nfs::Named<State7f8464Fn>(&::nfs::audio::VoiceState_81cb91)(frame[5], &frame[0]) < 0) {
        ::nfs::audio::AudioLibraryMutex::Leave();
        return false;
    }
    ::nfs::audio::AudioLibraryMutex::Leave();
    return frame[2] == 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007f8464, nfs::audio::IsIdle_7f8464);
NFS_DIAGNOSTIC_CODE(0x007f8464, nfs::audio::IsIdle_7f8464);
