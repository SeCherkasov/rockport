#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/voices/voice_player_playback.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// One more voice parameter setter over the 0x90-byte voice records whose
// block stands in 0x009C21F4. Belongs next to audio/voicesetters.cpp.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0081F1E2 -- hands the value to the callback at +0x70 of the 0x88-byte
// record of the voice, when there is one; cdecl, two words, `ret`, answers
// 0 (`xor eax,eax` at 0x0081F204).

// 0x00819FF6, 57 bytes. The value clamped to 0x800..0x2000 (signed:
// `jg` above the top, `jge` keeps it from the bottom up), stored as the
// half-word at +0x6E of the voice's record and passed on with the voice to
// 0x0081F1E2, whose answer stays in eax. Cdecl, two words, `ret`.
int SetClampedWord_819ff6(int voice, int value) {
    int clamped = value;
    if (value > 0x2000) {
        clamped = 0x2000;
    } else if (value < 0x800) {
        clamped = 0x800;
    }
    unsigned char* const records = Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable()));
    At<unsigned short>(records, static_cast<unsigned>(voice) * 0x90u +
                                    0x6eu) =
        static_cast<unsigned short>(clamped);
    return ::nfs::audio::VoicePlayerPlayback::Notify(voice, static_cast<unsigned>(clamped));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00819ff6, nfs::audio::SetClampedWord_819ff6);
NFS_DIAGNOSTIC_CODE(0x00819ff6, nfs::audio::SetClampedWord_819ff6);
