#include "game/memory/runtime_memory.h"
#include "game/memory/heap/general_heap.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



// zFoundation: the deleting release of an object that may own a heap
// buffer (bit 2 of +0x4, buffer at +0xC). Nothing in the image names the
// body.

namespace nfs::memory {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004655F0 Heap_Free and 0x00652B00 (a jump to the CRT free): cdecl,
// one stack word.
// 0x00652B00 answers in eax; the named seat drops it.
using Free652b00Fn = void*(void* block);

// 0x005C7E70, 47 bytes. With bit 2 of +0x4 set, a buffer at +0xC goes
// back to Heap_Free (not cleared); with bit 0 of the flag the object is
// freed through 0x00652B00. The object is the answer. Thiscall, `ret 0x4`.
void* NFS_THISCALL Delete_5c7e70(void* self, unsigned flags) {
    if ((At<unsigned char>(self, 0x4) & 0x4u) != 0) {
        void* const buffer = At<void*>(self, 0xc);
        if (buffer != nullptr) {
            ::nfs::memory::GeneralHeap::Free(buffer);
        }
    }
    if ((flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x005c7e70, nfs::memory::Delete_5c7e70);
NFS_DIAGNOSTIC_CODE(0x005c7e70, nfs::memory::Delete_5c7e70);
