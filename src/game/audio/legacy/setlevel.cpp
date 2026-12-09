#include "game/audio/device/audio_library_mutex.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int SetGroupLevel_81d0a3(int handle, int value);
void StoreThenNotify_4b2e40(void* handle, int value);
}  // namespace nfs::audio



// SetLevel, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004BB1D0, 66 bytes. Sets the level of a stream (header tag 'STRM',
// 0x4D525453, at the start of the block the handle points to): +0x50 takes
// the new value, and when the new and the old value fall on different
// sides of the threshold at +0x58 (threshold below value, signed) the
// change is announced (0x004B2E40, cdecl) with the handle and the new side.
// A null handle or another tag does nothing. Cdecl.
using AnnounceFn = void(void* handle, int above);
void SetLevel_4bb1d0(void** handle, int value) {
    if (handle == nullptr) {
        return;
    }
    void* const block = *handle;
    if (At<unsigned>(block, 0x0) != 0x4d525453u) {
        return;
    }
    const int old = At<int>(block, 0x50);
    At<int>(block, 0x50) = value;
    const int threshold = At<int>(block, 0x58);
    const int now = threshold < value ? 1 : 0;
    const int before = threshold < old ? 1 : 0;
    if (before != now) {
        ::nfs::Named<AnnounceFn>(&::nfs::audio::StoreThenNotify_4b2e40)(handle, now);
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {

}  // namespace

// 0x007F83C1, 48 bytes. Sets the level of the sound group whose handle is
// at +0xC: nothing (answers 0) when the handle is -1, else under the
// library lock (0x0081BCCB / 0x0081BCD9, cdecl) answers 0x0081D0A3 (cdecl,
// the handle and the value). thiscall, ret 0x4.
using Lock7f83c1Fn = int();
using Level7f83c1Fn = int(int handle, int value);

int NFS_THISCALL SetLevel_7f83c1(void* self, int value) {
    if (At<int>(self, 0xc) == -1) {
        return 0;
    }
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int answer =
        ::nfs::Named<Level7f83c1Fn>(&::nfs::audio::SetGroupLevel_81d0a3)(At<int>(self, 0xc), value);
    ::nfs::audio::AudioLibraryMutex::Leave();
    return answer;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004bb1d0, nfs::audio::SetLevel_4bb1d0);
NFS_DIAGNOSTIC_CODE(0x004bb1d0, nfs::audio::SetLevel_4bb1d0);
NFS_BIND_CODE(0x007f83c1, nfs::audio::SetLevel_7f83c1);
NFS_DIAGNOSTIC_CODE(0x007f83c1, nfs::audio::SetLevel_7f83c1);
