#include "game/audio/voices/voice_description_table.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int Shutdown_81b93c();
void ZeroFill_822050(void*, int);
}  // namespace nfs::audio



// Small bodies of the EA sound library's system layer (Snd::System):
// a count used by ReInit and the exit callback that shuts the library.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00821867, 31 bytes. Zeroes the 12-byte record through 0x00822050
// (cdecl, two words), counts the active voices of range 4 through
// 0x0082181C (cdecl, one word; the first call's two words are still on
// the stack), stores the count as the half word at +0 and answers it
// zero-extended. Called from Snd::System::ReInit (0x0081B841), which
// tests the answer. Cdecl, one word, `ret`.
using Zero821867Fn = void(void* block, int bytes);

unsigned Count_821867(void* record) {
    ::nfs::Named<Zero821867Fn>(&::nfs::audio::ZeroFill_822050)(record, 0xc);
    const unsigned short count = static_cast<unsigned short>(
        VoiceDescriptionTable::CountActiveInRange(4));
    At<unsigned short>(record, 0x0) = count;
    return count;
}

// 0x00822356, 5 bytes. `jmp 0x0081B93C`, the library shut down; its
// address is handed to atexit (0x007C5DF0) at 0x00820CA0 and stored at
// 0x0081D76E. The answer passes through. Cdecl, no words.
using Shutdown822356Fn = int();

int Shutdown_822356() {
    return ::nfs::Named<Shutdown822356Fn>(&::nfs::audio::Shutdown_81b93c)();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00821867, nfs::audio::Count_821867);
NFS_DIAGNOSTIC_CODE(0x00821867, nfs::audio::Count_821867);
NFS_BIND_CODE(0x00822356, nfs::audio::Shutdown_822356);
NFS_DIAGNOSTIC_CODE(0x00822356, nfs::audio::Shutdown_822356);
