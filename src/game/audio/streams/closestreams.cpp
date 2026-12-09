#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/voices/voice_description_table.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/legacy/class_00899580.h"

namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void* self);;
using Guarded_831782Fn = int NFS_THISCALL(void* self);;
int RegisterUnderMutex(void* fn);;
using RegisterUnderMutexFn = int(void* fn);;
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep16 {
}  // namespace nfs::sweep16



// CloseStreams, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x0081BCCB and 0x0081BCD9 -- the CRT lock and unlock. cdecl, no arguments.
using LockFn = int ();

// 0x00831782 -- thiscall, no stack arguments, bare `ret`. Given the first word
// of the object rather than the object.
using DestroyHeadFn = int NFS_THISCALL (void* head);
// 0x00831682 -- cdecl, one stack argument; it leaves through `jmp 0x0083103A`
// and the caller takes its four bytes back, so it is cdecl all the same.
using CrtFreeFn = int (void* block);

}  // namespace

// ---------------------------------------------------------------------------
// 0x004DC670 -- close whatever streams this object still has open and give its
// two buffers back. thiscall, no stack arguments, bare `ret`. It stands in
// three vtables, at slot 43 of 0x00899500 and slot 11 of the other two.
//
// The stream records start at [self+0x68] and are 0x18 bytes apart; the one
// tested is at -0x10 of the record and the handle closed is at its head. How
// many there are is re-read from [[self+0x18]+0xA8] on every turn, and only
// two counts run at all: the loop goes on while the count is 1 or 2 and the
// index is below it. Any other count -- zero, or something the caller has just
// written -- stops it at once, which is why the two comparisons are written
// out rather than folded into one `index < count`.
//
// The close is wrapped in the CRT's own lock, which is what says the handle is
// a CRT stream rather than a Win32 one.
//
// The two buffers at [self+0x28] and [self+0x30] are freed head-first: the
// word at the head of each is a sub-object with a destructor of its own, and
// only then does the block go back.
// ---------------------------------------------------------------------------
void NFS_THISCALL CloseStreams_4dc670(void* self) {
    auto* const object = static_cast<::nfs::audio::Class_00899580*>(self);
    int index = 0;
    unsigned char* record = static_cast<unsigned char*>(self) + 0x68;
    for (;;) {
        const int count = At<int>(object->field_18, 0xa8);
        if (!((count == 1 || count == 2) && index < count)) {
            break;
        }
        if (*reinterpret_cast<void**>(record - 0x10) != nullptr) {
            ::nfs::audio::AudioLibraryMutex::Enter();
            ::nfs::audio::VoiceDescriptionTable::SetGroupLevel(
                reinterpret_cast<int>(*reinterpret_cast<void**>(record)), 0);
            ::nfs::audio::AudioLibraryMutex::Leave();
        }
        ++index;
        record += 0x18;
    }

    void* first = object->field_28;
    if (first != nullptr) {
        void* const head = At<void*>(first, 0x00);
        if (head != nullptr) {
            ::nfs::Named<::nfs::audio::Guarded_831782Fn>(&::nfs::audio::Guarded_831782)(head);
        }
        ::nfs::Named<::nfs::audio::RegisterUnderMutexFn>(&::nfs::audio::RegisterUnderMutex)(first);
        object->field_28 = nullptr;
    }

    void* second = object->field_30;
    if (second != nullptr) {
        void* const head = At<void*>(second, 0x00);
        if (head != nullptr) {
            ::nfs::Named<::nfs::audio::Guarded_831782Fn>(&::nfs::audio::Guarded_831782)(head);
        }
        ::nfs::Named<::nfs::audio::RegisterUnderMutexFn>(&::nfs::audio::RegisterUnderMutex)(second);
        object->field_30 = nullptr;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004dc670, nfs::audio::CloseStreams_4dc670);
NFS_DIAGNOSTIC_CODE(0x004dc670, nfs::audio::CloseStreams_4dc670);
