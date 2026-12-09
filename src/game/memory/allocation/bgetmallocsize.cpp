#include "core/hook.h"
#include "core/original.h"

namespace nfs::b15 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b15

namespace nfs::memory {

// =========================================================== unknown ====

using nfs::b15::At;

// --------------------------------------------------------- accessors ----

// 0x0045F150. The distance between the two cursors of a block.
int bCountFreeSlots(const void* self) {
    return At<unsigned>(self, 0x2c) - At<unsigned>(self, 0x18);
}

// 0x00460AF0, and the bare jmp at 0x005C5700 that lands on it. The word
// stored four bytes ahead of an allocation is its size; a null block has no
// size rather than faulting.
unsigned bGetMallocSize(const void* block) {
    if (block == nullptr) {
        return 0u;
    }
    return *(reinterpret_cast<const unsigned*>(block) - 1);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x0045f150, nfs::memory::bCountFreeSlots);
NFS_DIAGNOSTIC_CODE(0x0045f150, nfs::memory::bCountFreeSlots);
NFS_BIND_CODE(0x00460af0, nfs::memory::bGetMallocSize);
NFS_DIAGNOSTIC_CODE(0x00460af0, nfs::memory::bGetMallocSize);

// 0x005C5700 is a bare `jmp 0x460AF0`. Its relay in msvc/relay.cpp is
// declared thiscall with the object in ecx and nothing on the stack, while
// the target is cdecl with one stack argument: the bare jmp let the caller's
// frame through untouched, and a relay that calls the target by name would
// build one instead. So the implementation goes straight onto the relay's
// address and Relay_5c5700 goes away -- the same move batch 14 made for
// 0x008367F0 and 0x00444E40.
NFS_BIND_CODE(0x005c5700, nfs::memory::bGetMallocSize);
NFS_DIAGNOSTIC_CODE(0x005c5700, nfs::memory::bGetMallocSize);
