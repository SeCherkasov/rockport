#include "game/time/published_clock_ticks.h"
#include "core/hook.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"



// 0x0070CC30, 339 bytes, cdecl, bare `ret` -- one argument, `[esp+0x28]` at
// 0x0070CC49, and no deeper slot is read. One caller, 0x00714410, and it takes
// the answer: four separate values leave in eax.
//
// The subject is the object the argument points at. Three of its fields are
// touched: the flag byte at +0x3E, the key at +0x08 and the stamp at +0x10.
//
// The first flag bit is a hard stop (0x0070CC4D): a subject carrying it
// answers 4 without doing anything, and without a handle ever being bound.
//
// Otherwise a handle is bound by name, and the name is the value the table at
// 0x009933F0 keeps against the subject's +0x08 -- FindPairValue_4CB270, ours
// since attrib/indexqueries.cpp, over the same eight-byte pairs
// attrib/collectionpairtable.cpp fills. The bind is
// HandleBindByKey<Lookup_4b8880>, a file-local template instantiation of
// attrib/bind.cpp, so it is reached by address and with CodeAt.
//
// The second flag bit gates a delay. When it stands, the attribute 0xFFBDAD32
// -- no name in `python3 -m nfsre names` -- is read as a float threshold
// (falling back on the shared four-byte default) and compared against the
// ticks that have gone by since the stamp: the counter at 0x00925AE8 less
// +0x10, taken as a SIGNED int (`fild` at 0x0070CCB2) and scaled by the
// constant at 0x00890984. Nothing is stored between the multiply and the
// compare, so both sides stay at x87 width.
//
// `test ah,0x5` with `jp` at 0x0070CCC5, and parity there holds for "greater",
// "equal" and "unordered" alike, so the branch that carries on is
// `!(elapsed < threshold)` and a NaN carries on with it -- the reading
// docs/RULES.md records for that mask. Too soon is the answer 4 again. Late
// enough, and the stamp is moved up to the counter read for the comparison --
// the same ecx, not a second read -- and the second flag bit is cleared.
//
// The cell the elapsed count is put in for `fild` is the home slot of the only
// argument, dead by then; MSVC reuses those and here it is a plain local.
//
// Last comes the attribute 'interrupt', 0xAECBB4AD, one byte with the shared
// one-byte default behind it. A zero byte ends the body with 0. A non-zero one
// runs 0x0070C600 on the subject with a minus one, and its answer is what
// leaves -- except that a zero from it becomes 1 (0x0070CD39), so 0 stays the
// answer of the byte alone.
//
// The MSVC exception frame -- `push -1`, the scope table at 0x0087FB58, the
// fs:0 link and the trylevel writes at 0x0070CC77, 0x0070CCCB, 0x0070CD28 and
// 0x0070CD64 -- is not reproduced.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(int value) { return value; }

// 0x0070C600, not ours yet: cdecl, two words.
using RunFn = int(void* subject, int mode);

inline constexpr unsigned kDelayKey = 0xffbdad32u;
inline constexpr unsigned kInterruptKey = 0xaecbb4adu;  // 'interrupt'

}  // namespace

int TryInterrupt_70cc30(void* subject) {
    if ((At<unsigned char>(subject, 0x3e) & 0x1u) != 0) {
        return 4;
    }

    CollectionHandle handle;
    CollectionHandle::BindSpeech(
        &handle, SpeechHashIDMap::Lookup(At<unsigned>(subject, 0x8)));

    if ((At<unsigned char>(subject, 0x3e) & 0x2u) != 0) {
        void* threshold = handle.ValuePointer(kDelayKey, 0);
        if (threshold == nullptr) {
            threshold = DefaultValuePtr(4u);
        }
        const float wait = *static_cast<const float*>(threshold);

        const unsigned now = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
        const int gone = static_cast<int>(now - At<unsigned>(subject, 0x10));
        if (Wide(gone) * NFS_OBJ(sharedQuarterMillisecond) < wait) {
            HandleRelease(&handle);
            return 4;
        }

        At<unsigned>(subject, 0x10) = now;
        At<unsigned char>(subject, 0x3e) &= 0xfdu;
    }

    void* interrupt = handle.ValuePointer(kInterruptKey, 0);
    if (interrupt == nullptr) {
        interrupt = DefaultValuePtr(1u);
    }
    if (*static_cast<const unsigned char*>(interrupt) == 0) {
        HandleRelease(&handle);
        return 0;
    }

    const int answered = ::nfs::CodeAt<RunFn>(0x0070c600u)(subject, -1);
    HandleRelease(&handle);
    return answered != 0 ? answered : 1;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0070cc30, nfs::attrib::TryInterrupt_70cc30);
NFS_DIAGNOSTIC_CODE(0x0070cc30, nfs::attrib::TryInterrupt_70cc30);
