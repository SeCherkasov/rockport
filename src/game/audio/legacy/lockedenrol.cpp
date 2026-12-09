#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// The locked front of Enrol_8215fc (audio/streamrecord.cpp), called from
// ForwardThenStore_81da87 (audio/devicetables.cpp) with its object.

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

// 0x0081BCCB EnterLibraryLock_81bccb and 0x0081BCD9 LeaveLibraryLock_81bcd9
// (audio/librarylock.cpp): cdecl, no arguments.
using Lock822428Fn = int();

// 0x008215FC, Enrol_8215fc: cdecl, three words; the record.
using Enrol822428Fn = void*(unsigned owner, int which, const void* source);

// 0x00822428, 44 bytes. Under the library lock, Enrol_8215fc runs on the
// word at 0x009C2046 (zero-extended), the object's +0x4 and the source,
// and its answer is ours. Cdecl, bare `ret`.
void* EnrolLocked_822428(void* object, const void* source) {
    ::nfs::audio::AudioLibraryMutex::Enter();
    void* const record = ::nfs::CodeAt<Enrol822428Fn>(0x008215fcu)(
        Global<uint16_t>(NFS_ADDR(AudioSettingsState().page.format.rate)), At<int>(object, 0x4), source);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return record;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00822428, nfs::audio::EnrolLocked_822428);
NFS_DIAGNOSTIC_CODE(0x00822428, nfs::audio::EnrolLocked_822428);
