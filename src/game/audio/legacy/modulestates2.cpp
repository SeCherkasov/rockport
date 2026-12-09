#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// Next to audio/modulestates.cpp: the tail of the module loader 0x0081AD4D
// at its own address. The loader reaches it by `jmp 0x0081AD14` (0x0081ADC2)
// after popping its only saved register, so the stack holds nothing but the
// loader's return address -- a cdecl call with no arguments. modulestates.cpp
// writes the same steps out as FinishAndUnregister.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0081BCCB and 0x0081BCD9: the guard pair stepping 0x009C2189, cdecl,
// nothing taken. 0x0081EAE9: cdecl, one stack word. 0x0081BA76: cdecl, one
// stack word.
using Guard_81ad14Fn = int ();

// 0x0081AD14, 57 bytes. Under the guard the record keyed by 0x009C1AF0 is
// removed, and the one at 0x009C1AEC when there is one; the loader
// 0x0081AD4D is taken off the callback list and 0x009C1BF3 cleared. No
// register is read. Bare `ret`.
void FinishAndUnregister_81ad14() {
    ::nfs::audio::AudioLibraryMutex::Enter();
    ::nfs::audio::AudioRecordArena::Release(
        NFS_OBJ(bss_009C1AF0));
    const unsigned second = Global<unsigned>(NFS_AT(bss_009C1AEC));
    if (second != 0) {
        ::nfs::audio::AudioRecordArena::Release(second);
    }
    ::nfs::audio::AudioLibraryMutex::Leave();
    ::nfs::audio::SoundCallbackRegistry::Remove(
        CodeAddress<SoundCallbackRegistry::Callback*>(0x0081ad4du));
    NFS_OBJ(bss_009C1BF3) = 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081ad14, nfs::audio::FinishAndUnregister_81ad14);
NFS_DIAGNOSTIC_CODE(0x0081ad14, nfs::audio::FinishAndUnregister_81ad14);
