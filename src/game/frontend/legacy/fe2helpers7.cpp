#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"


// Assign, Notify, Release, Resize, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


}  // namespace


}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

}  // namespace

// 0x005ACEB0, 16 bytes. Stores the argument in both words +0x00 and
// +0x04. Thiscall, one stack word, `ret 0x4`, answers this.
void* NFS_THISCALL Assign_5aceb0(void* self, unsigned value) {
    At<unsigned>(self, 0x0u) = value;
    At<unsigned>(self, 0x4u) = value;
    return self;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005AD9D0, 55 bytes. Resizes a word array (+0x0 block, +0x4 count): the
// old block goes to 0x00652B10 (a jump to the CRT free, cdecl), the
// pointer is cleared, and a non-zero count gets a fresh block of count*4
// bytes from 0x00652AD0 (a jump to the CRT allocator, cdecl). The count is
// stored either way. thiscall, `ret 0x4`.

void NFS_THISCALL Resize_5ad9d0(void* self, unsigned count) {
    ::nfs::memory::runtime::Release(At<void*>(self, 0x0));
    At<void*>(self, 0x0) = nullptr;
    if (count != 0) {
        At<void*>(self, 0x0) =
            ::nfs::memory::runtime::Allocate(count * 4);
    }
    At<unsigned>(self, 0x4) = count;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005aceb0, nfs::frontend::Assign_5aceb0);
NFS_DIAGNOSTIC_CODE(0x005aceb0, nfs::frontend::Assign_5aceb0);
NFS_BIND_CODE(0x005ad9d0, nfs::frontend::Resize_5ad9d0);
NFS_DIAGNOSTIC_CODE(0x005ad9d0, nfs::frontend::Resize_5ad9d0);
