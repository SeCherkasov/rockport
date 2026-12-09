#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int BumpCounter_81ab00();
void AdvanceModuleLoad_81ad4d();
}  // namespace nfs::audio



// The start of a module load in the EA sound library (unit 19): the
// request is written into the load state around 0x009C1AC0..0x009C1BF3
// that AdvanceModuleLoad_81ad4d (audio/modulestates.cpp) then steps.
// Called from BeginLoad_4cffa0 (audio/soundload.cpp).

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0081BCCB / 0x0081BCD9, the library lock (audio/librarylock.cpp):
// cdecl, no words; answers dropped here.
using Lock81b065Fn = int();
// 0x0081E9E7, ArenaAlloc_81e9e7 (audio/devicetables.cpp): cdecl, one word.
// 0x0081AB00, BumpCounter_81ab00 (audio/deviceprops.cpp): cdecl, no words.
using Counter81b065Fn = int();
// 0x00862ADE, the relay to FILESYS_open 0x007EE03A
// (audio/streamrelays.cpp): cdecl, four words.
using Open81b065Fn = unsigned(const char* name, unsigned mode,
                              unsigned priority, unsigned context);
// 0x0081BA5D, SoundCallbackRegistry::Append (audio/device/sound_callback_registry.cpp): cdecl, one word.
// 0x0081AD4D, AdvanceModuleLoad_81ad4d (audio/modulestates.cpp): cdecl,
// no words.
using Advance81b065Fn = void();

// 0x0081B065, 289 bytes. With the library down (byte 0x009C2188 clear)
// answers -10. Otherwise the last three arguments go to 0x009C1AF4,
// 0x009C1AC4 and 0x009C1AE0, the busy byte 0x009C1BF3 is set and the
// result byte 0x009C1AC0 cleared; under the library lock the path is
// copied into an arena block (length walked by hand, 0x009C1AF0), `mode`
// goes to 0x009C1ADC, a non-empty `alternate` is copied likewise into
// 0x009C1AEC (else that word is cleared) and `flags` goes to 0x009C1AD4.
// After the lock: 0x009C1ABC and 0x009C1ACC to -1, byte 0x009C1AC8
// cleared, 0x009C1AD0 from the word at 0x0090BCE0, the ticket
// 0x009C1AE8 from 0x0081AB00, the file opened (0x00862ADE: path, 1, the
// word 0x009C1AD0 read back, 0) into 0x009C1AD8, the stepper 0x0081AD4D
// registered as a callback and run once. The answer is the ticket
// 0x009C1AE8 while the busy byte is still set, else the result byte
// sign-extended. Cdecl, seven words (the caller's `add esp,0x1C`), bare
// `ret`.
int StartModuleLoad_81b065(const char* path, unsigned mode,
                           const char* alternate, unsigned flags,
                           unsigned first, unsigned second, unsigned done) {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        return -10;
    }
    Global<unsigned>(NFS_AT(bss_009C1AF4)) = first;
    NFS_OBJ(bss_009C1AC4) = second;
    NFS_OBJ(bss_009C1BF3) = 1;
    Global<unsigned>(NFS_AT(bss_009C1AE0)) = done;
    Global<unsigned char>(NFS_AT(bss_009C1AC0)) = 0;

    ::nfs::audio::AudioLibraryMutex::Enter();
    char* const copy = static_cast<char*>(::nfs::audio::AudioRecordArena::Allocate(static_cast<int>(::nfs::TextLength(path) + 1u)));
    Global<char*>(NFS_AT(bss_009C1AF0)) = copy;
    ::nfs::CopyText(copy, path);
    NFS_OBJ(bss_009C1ADC) = mode;
    if (alternate != nullptr && *alternate != '\0') {
        char* const other = static_cast<char*>(::nfs::audio::AudioRecordArena::Allocate(static_cast<int>(::nfs::TextLength(alternate) + 1u)));
        Global<char*>(NFS_AT(bss_009C1AEC)) = other;
        ::nfs::CopyText(other, alternate);
    } else {
        Global<char*>(NFS_AT(bss_009C1AEC)) = nullptr;
    }
    NFS_OBJ(bss_009C1AD4) = flags;
    ::nfs::audio::AudioLibraryMutex::Leave();

    Global<int>(NFS_AT(bss_009C1ABC)) = -1;
    Global<int>(NFS_AT(bss_009C1ACC)) = -1;
    Global<unsigned char>(NFS_AT(bss_009C1AC8)) = 0;
    NFS_OBJ(bss_009C1AD0) = NFS_OBJ(data_0090BCE0);
    Global<int>(NFS_AT(bss_009C1AE8)) = ::nfs::Named<Counter81b065Fn>(&::nfs::audio::BumpCounter_81ab00)();
    NFS_OBJ(bss_009C1AD8) = ::nfs::CodeAt<Open81b065Fn>(0x00862adeu)(
        path, 1u, NFS_OBJ(bss_009C1AD0), 0u);
    ::nfs::audio::SoundCallbackRegistry::Append(
        CodeAddress<SoundCallbackRegistry::Callback*>(0x0081ad4du));
    ::nfs::Named<Advance81b065Fn>(&::nfs::audio::AdvanceModuleLoad_81ad4d)();

    if (NFS_OBJ(bss_009C1BF3) != 0) {
        return Global<int>(NFS_AT(bss_009C1AE8));
    }
    return static_cast<signed char>(Global<unsigned char>(NFS_AT(bss_009C1AC0)));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081b065, nfs::audio::StartModuleLoad_81b065);
NFS_DIAGNOSTIC_CODE(0x0081b065, nfs::audio::StartModuleLoad_81b065);
