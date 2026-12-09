#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// ReleaseRefCountedRange, zFoundation.obj.

namespace nfs::stl {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}
using FreeBlockFn = void* (void*);

}  // namespace

// 0x005D5470. Walk a run of pointers and drop a reference on each. The count
// sits in the block's own first word, and the block goes back when the count
// reaches zero -- the second read of the slot is the original's, not a copy of
// the first.
void ReleaseRefCountedRange_5d5470(void** first, void** last) {
    while (first != last) {
        void* const held = *first;
        if (--At<unsigned>(held, 0x0) == 0u) {
            void* const block = *first;
            if (block != nullptr) {
                ::nfs::memory::runtime::Release(block);
            }
        }
        ++first;
    }
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x005d5470, nfs::stl::ReleaseRefCountedRange_5d5470);
NFS_DIAGNOSTIC_CODE(0x005d5470, nfs::stl::ReleaseRefCountedRange_5d5470);
