#include "game/memory/pools/fast_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"


// Bodies of zWorld2.obj that have no file of their own yet.


namespace nfs::sweep04 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const unsigned char*>(self) + offset);
}

}  // namespace

}  // namespace nfs::sweep04


namespace nfs::memory {

// memory/fastmem.cpp -- 0x005D0370, the pool the original reaches with
// `mov ecx,0x925b30`.
struct FastMem;
void NFS_THISCALL FastMemFree(FastMem* self, void* block, unsigned size,
                              const char* tag);

}  // namespace nfs::memory

namespace nfs::sweep04 {

// ---------------------------------------------------------------------------
// Field-clearing releases guarded by a lazy handle/table (0x0077C6E0,
// 0x0076E2D0, 0x00782EE0, 0x007831E0, 0x00786940, 0x007668A0).
// ---------------------------------------------------------------------------

// 0x0077C6E0. Frees a table hanging off self[4] back to FastMem, sized from
// the element-count difference self[0xc]-self[4] (already a byte count in
// the original divided by 10 then scaled by 40 -- the same magic-multiply
// division the compiler produces for signed /10, transcribed as plain
// division so the generated code matches instruction for instruction).
void NFS_THISCALL ReleaseTable_77c6e0(void* self) {
    void* const table = At<void*>(self, 0x4u);
    if (table != nullptr) {
        // The magic 0x66666667 with `sar edx,4` is a division by forty, and
        // forty is the element: the pair `lea eax,[eax+eax*4]; shl eax,3`
        // multiplies it straight back. FastMem::Free reads the free list out
        // of the size it is handed rather than out of the block, so a size
        // that is off frees into the wrong list and the damage surfaces
        // somewhere else entirely.
        int const span = static_cast<int>(At<unsigned>(self, 0xcu)) -
                         static_cast<int>(At<unsigned>(self, 0x4u));
        unsigned const size = static_cast<unsigned>(span / 40 * 40);
        ::nfs::memory::FastMemFree(
            reinterpret_cast<::nfs::memory::FastMem*>(NFS_AT(fastMemoryPool)), table, size,
            nullptr);
    }
    // The three stores sit past 0x0077C715, where both branches meet: the
    // original clears them whether or not there was a table to give back.
    At<unsigned>(self, 0x4u) = 0u;
    At<unsigned>(self, 0x8u) = 0u;
    At<unsigned>(self, 0xcu) = 0u;
}

}  // namespace nfs::sweep04

NFS_BIND_CODE(0x0077c6e0, nfs::sweep04::ReleaseTable_77c6e0);
NFS_DIAGNOSTIC_CODE(0x0077c6e0, nfs::sweep04::ReleaseTable_77c6e0);
NFS_BIND_CODE(0x0077f930, nfs::sweep04::ReleaseTable_77c6e0);
NFS_DIAGNOSTIC_CODE(0x0077f930, nfs::sweep04::ReleaseTable_77c6e0);
