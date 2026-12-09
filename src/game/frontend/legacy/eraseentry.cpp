#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL SetCount_5bb370(void* self, unsigned count);
}  // namespace nfs::frontend


namespace nfs::frontend {

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x005BB520. Takes one twelve-byte entry out of the array at +0x14 and closes
// the gap. The count at +0x10 is not touched here: 0x005BB370 is handed the
// count less one and does that.
//
// The word at +0 of the entry names what the entry holds, and one range of
// names owns something that has to be given back: 0x200 through 0x204 with
// 0x203 left out. For those the pointer at +4 goes to 0x00652B10 first.
//
// The tail is shifted with `rep movsd` written by hand. A copy loop in C++ is
// handed to memmove at -O3, and the original makes no call there; the
// instruction the original uses has neither problem.
void NFS_THISCALL EraseEntry_5bb520(void* self, unsigned index) {
    unsigned char* const base = At<unsigned char*>(self, 0x14);
    unsigned char* const slot = base + index * 12u;

    const unsigned kind = At<unsigned>(slot, 0x0);
    if (kind >= 0x200u && kind <= 0x204u && kind != 0x203u) {
        ::nfs::memory::runtime::Release(At<void*>(slot, 0x4));
    }
    At<unsigned>(slot, 0x4) = 0;

    const unsigned count = At<unsigned>(self, 0x10);
    if (index + 1u < count) {
        unsigned* to = reinterpret_cast<unsigned*>(
            At<unsigned char*>(self, 0x14) + index * 12u);
        unsigned* from = to + 3;
        unsigned words = (count - index - 1u) * 3u;
        __asm__ __volatile__("rep movsl"
                             : "+D"(to), "+S"(from), "+c"(words)
                             :
                             : "memory");
    }

    // The two words the original clears are +0 and +4 of the entry that has
    // just been left over at the end. It reaches them by recomputing the base
    // and the count each time, and that is kept: 0x00652B10 above is free to
    // have moved either.
    ::nfs::StoreWord(At<unsigned char*>(self, 0x14) +
                         At<unsigned>(self, 0x10) * 12u - 12u,
                     0x0, 0u);
    ::nfs::StoreWord(At<unsigned char*>(self, 0x14) +
                         At<unsigned>(self, 0x10) * 12u - 12u,
                     0x4, 0u);

    ::nfs::Named<void NFS_THISCALL(void*, unsigned)>(&::nfs::frontend::SetCount_5bb370)(
        self, At<unsigned>(self, 0x10) - 1u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bb520, nfs::frontend::EraseEntry_5bb520);
NFS_DIAGNOSTIC_CODE(0x005bb520, nfs::frontend::EraseEntry_5bb520);
