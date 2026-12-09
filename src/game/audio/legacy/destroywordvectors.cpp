#include "core/hook.h"
#include "game/memory/legacy/memory.h"

// DestroyWordVectors, zSpeech.obj.

// 0x0070EA70, 381 bytes. The destructor of a record made of seven
// vector<T> over the four-byte element, and of nothing else: there is no
// vtable store, no other member touched, and the object itself is not freed --
// its one caller, 0x0070EBF0, is the destructor of whatever holds it.
//
// The seven live at +0x00, +0x10, +0x20, +0x30, +0x40, +0x50 and +0x60, four
// words each in the layout game/stl/vectors/vector.h writes out: the empty allocator,
// then _First, _Last and _End. The body reads _First at +0x04 of each and
// _End at +0x0C, which is what fixes both the stride and the width.
//
// They are released back to front, which is the order a compiler generates
// for members and the order the SEH state word walks: 5, 4, 3, 2, 1, 0 and
// then -1 at the last. The frame itself is not reproduced -- there is nothing
// here that can throw, and this module is built without unwinding.
//
// Each release is the same three steps: hand the block back if _First is not
// null, then null all three pointers whether it was or not. The size handed
// to the pool is in bytes and is worked out as `(_End - _First) / 4 * 4` --
// the element count multiplied straight back up, which the original spells
// out as `sar 2` and then `shl 2` in four of the seven and as
// `lea edx,[eax*4]` in the other three. Approximating it is not allowed:
// FastMem::Free picks the free list from the size it is given.
//
// The pool is reached directly, with its object as the immediate 0x00925B30
// and a null tag, exactly as the original does at all seven call sites.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// One vector<T> at `base`, emptied and its storage returned.
void ReleaseWordVector(void* self, unsigned base) {
    unsigned char* const first = At<unsigned char*>(self, base + 0x4u);
    if (first != nullptr) {
        unsigned char* const end = At<unsigned char*>(self, base + 0xcu);
        const unsigned count = static_cast<unsigned>((end - first) / 4);
        ::nfs::memory::PoolFree(first, count * 4u, nullptr);
    }
    At<unsigned char*>(self, base + 0x4u) = nullptr;
    At<unsigned char*>(self, base + 0x8u) = nullptr;
    At<unsigned char*>(self, base + 0xcu) = nullptr;
}

}  // namespace

void NFS_THISCALL DestroyWordVectors_70ea70(void* self) {
    ReleaseWordVector(self, 0x60u);
    ReleaseWordVector(self, 0x50u);
    ReleaseWordVector(self, 0x40u);
    ReleaseWordVector(self, 0x30u);
    ReleaseWordVector(self, 0x20u);
    ReleaseWordVector(self, 0x10u);
    ReleaseWordVector(self, 0x00u);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070ea70, nfs::audio::DestroyWordVectors_70ea70);
NFS_DIAGNOSTIC_CODE(0x0070ea70, nfs::audio::DestroyWordVectors_70ea70);
