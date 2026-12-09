#include "game/memory/runtime_memory.h"
#include "game/array/element_lifetime.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"



// FreeResponses, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005AD9D0, 55 bytes. Resizes a word array (+0x0 block, +0x4 count): the
// old block goes to 0x00652B10 (a jump to the CRT free, cdecl), the
// pointer is cleared, and a non-zero count gets a fresh block of count*4
// bytes from 0x00652AD0 (a jump to the CRT allocator, cdecl). The count is
// stored either way. thiscall, `ret 0x4`.

// 0x005BB330, 53 bytes. Frees the response array (+0x14, count word in
// front of it): the `eh vector destructor iterator` (0x007C8F50, stdcall,
// four words) runs FEResponse's destructor 0x005B6DC0 over the 12-byte
// records, the block from its count word goes to 0x00652B10 (the CRT
// free, cdecl), and the array and count (+0x10) are cleared. thiscall,
// bare `ret`.
using VectorDtor5bb330Fn = void NFS_STDCALL(void* block, unsigned size,
                                            unsigned count,
                                            unsigned destructor);

void NFS_THISCALL FreeResponses_5bb330(void* self) {
    unsigned char* const array = At<unsigned char*>(self, 0x14);
    if (array != nullptr) {
        unsigned* const counted = reinterpret_cast<unsigned*>(array) - 1;
        ::nfs::array::DestroyElements(array, 0xc, *counted,
            reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(CodeAddress(0x005b6dc0u)));
        ::nfs::memory::runtime::Release(counted);
    }
    At<void*>(self, 0x14) = nullptr;
    At<unsigned>(self, 0x10) = 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bb330, nfs::frontend::FreeResponses_5bb330);
NFS_DIAGNOSTIC_CODE(0x005bb330, nfs::frontend::FreeResponses_5bb330);
