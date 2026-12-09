#include "game/memory/pools/fast_memory.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/collision/wcollisiontrilist.h"
#include "core/original_data/shared/objects.h"

// WCollisionTriList_clear_all, zWorld2.obj.

namespace nfs::memory {
struct FastMem;
void NFS_THISCALL FastMemFree(FastMem* self, void* block, unsigned size,
                              const char* tag);
}  // namespace nfs::memory

namespace nfs::sweep13 {

namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

}  // namespace

// 0x00781580. Frees a FastMem-backed array of owned pointers at [+0x4,+0x8),
// destroying the triangle array owned by each non-null element
// before returning it (fixed size 0x10, matching the original's `push
// 0x10`); the loop reloads the end pointer after every element, exactly as
// the original re-reads [edi+8] each iteration rather than caching it. The
// backing buffer itself, [+0x4,+0xC), is freed afterwards with its exact
// byte length (a `sar 2; shl 2` round trip in the original, kept as-is
// rather than simplified to a plain subtraction). All four header fields
// are cleared unconditionally at the end, whether or not either free ran.
void NFS_THISCALL WCollisionTriList_clear_all(void* self) {
    auto* const triList = static_cast<::nfs::world::WCollisionTriList*>(self);
    auto* const fastmem = reinterpret_cast<memory::FastMem*>(NFS_AT(fastMemoryPool));
    unsigned char* cursor = At<unsigned char*>(self, 0x4u);
    unsigned char* limit = At<unsigned char*>(self, 0x8u);
    if (cursor != limit) {
        do {
            void* const element = *reinterpret_cast<void**>(cursor);
            if (element != nullptr) {
                world::ReleaseCollisionTriangleArray(element);
                memory::FastMemFree(fastmem, element, 0x10u, nullptr);
            }
            limit = At<unsigned char*>(self, 0x8u);
            cursor += 4u;
        } while (cursor != limit);
    }
    unsigned char* const begin = At<unsigned char*>(self, 0x4u);
    if (begin != nullptr) {
        unsigned char* const capacity_end = At<unsigned char*>(self, 0xcu);
        int span = static_cast<int>(capacity_end - begin);
        span = (span >> 2) << 2;
        memory::FastMemFree(fastmem, begin, static_cast<unsigned>(span), nullptr);
    }
    At<void*>(self, 0x4u) = nullptr;
    At<void*>(self, 0x8u) = nullptr;
    At<void*>(self, 0xcu) = nullptr;
    triList->field_10 = nullptr;
}

}  // namespace nfs::sweep13

NFS_BIND_CODE(0x00781580, nfs::sweep13::WCollisionTriList_clear_all);
NFS_DIAGNOSTIC_CODE(0x00781580, nfs::sweep13::WCollisionTriList_clear_all);
