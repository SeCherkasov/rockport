#include "game/memory/byte_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/legacy/soundai.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// TakePendingOfKind, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

}  // namespace


// The tail the four arms of 0x0070DB50 share: the value is taken out of the
// array, everything past it slides down one word, and the end at +0x70 comes
// back by four. This is not a function of the game -- the original has it four
// times over, once inside each arm -- so it is called by name and not through
// an address.
inline int LiftPendingEntry_70db50(void* self, int* found) {
    const int value = *found;
    unsigned char* const after = reinterpret_cast<unsigned char*>(found + 1);
    const unsigned bytes = static_cast<unsigned>(
        ((At<unsigned char*>(self, 0x70) - after) >> 2) << 2);
    ::nfs::memory::Copy(found, after,
                                                                  bytes);
    At<unsigned char*>(self, 0x70) = At<unsigned char*>(self, 0x70) - 4;
    return value;
}

// 0x0070DB50. The first pending word of the asked-for kind taken off the array
// the object keeps between +0x6C and +0x70. Kind one wants three, four or
// five; kind two wants six, seven or eight; kind three wants nine alone; and
// anything else wants any of three through eight. Nothing there of that kind,
// or nothing there at all, answers minus one.
//
// The end is read once and held: the scan compares against the value it had
// when it started, not against the one the removal leaves behind.
int NFS_THISCALL TakePendingOfKind_70db50(void* self, int kind) {
    auto* const soundai = static_cast<::nfs::audio::SoundAI*>(self);
    int* const first = soundai->field_6c;
    if (first == nullptr) {
        return -1;
    }
    if (((At<unsigned char*>(self, 0x70) -
          reinterpret_cast<unsigned char*>(first)) >> 2) == 0) {
        return -1;
    }

    int* const begin = soundai->field_6c;
    int* const end = At<int*>(self, 0x70);
    for (int* walk = begin; walk < end; ++walk) {
        const int what = *walk;
        bool wanted;
        if (kind == 1) {
            wanted = what == 3 || what == 4 || what == 5;
        } else if (kind == 2) {
            wanted = what == 6 || what == 7 || what == 8;
        } else if (kind == 3) {
            wanted = what == 9;
        } else {
            wanted = what == 3 || what == 4 || what == 5 || what == 6 ||
                     what == 7 || what == 8;
        }
        if (wanted) {
            return LiftPendingEntry_70db50(self, walk);
        }
    }
    return -1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070db50, nfs::audio::TakePendingOfKind_70db50);
NFS_DIAGNOSTIC_CODE(0x0070db50, nfs::audio::TakePendingOfKind_70db50);
