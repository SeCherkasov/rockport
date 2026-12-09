#include "game/memory/allocation/attribute_allocator.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/file/legacy/file.h"
#include "game/memory/pools/objpool.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep23 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn VirtualAt(void* self, unsigned slot) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(self);
    return *reinterpret_cast<Fn*>(table + slot);
}

}  // namespace

// 0x00661E20, 0x00662E20, 0x00663C00. Give the sixteen-byte-per-element array
// back to whatever allocator the pointer at 0x008F7EA8 names at this moment —
// the game swaps that pointer while it reads each attribute file, so the
// allocator has to be read here and not remembered. The low bit of +0xC says
// the array is not ours to free, and it is the only bit that survives.
void NFS_THISCALL ReleaseArray_661e20(void* self) {
    if ((At<unsigned>(self, 0x0c) & 1u) == 0) {
        void* const allocator = ::nfs::memory::CurrentAttributeAllocatorSlot();
        using FreeFn = void(NFS_THISCALL*)(void*, void*, unsigned, unsigned);
        VirtualAt<FreeFn>(allocator, 4)(allocator, At<void*>(self, 0x00),
                                        At<unsigned>(self, 0x04) << 4, 0);
        At<unsigned>(self, 0x00) = 0;
        At<unsigned>(self, 0x04) = 0;
    }
    const unsigned kept = At<unsigned>(self, 0x0c) & 1u;
    At<unsigned>(self, 0x08) = 0;
    At<unsigned>(self, 0x0c) = kept;
}

}  // namespace nfs::sweep23

NFS_BIND_CODE(0x00661e20, nfs::sweep23::ReleaseArray_661e20);
NFS_DIAGNOSTIC_CODE(0x00661e20, nfs::sweep23::ReleaseArray_661e20);
NFS_BIND_CODE(0x00662e20, nfs::sweep23::ReleaseArray_661e20);
NFS_DIAGNOSTIC_CODE(0x00662e20, nfs::sweep23::ReleaseArray_661e20);
NFS_BIND_CODE(0x00663c00, nfs::sweep23::ReleaseArray_661e20);
NFS_DIAGNOSTIC_CODE(0x00663c00, nfs::sweep23::ReleaseArray_661e20);
