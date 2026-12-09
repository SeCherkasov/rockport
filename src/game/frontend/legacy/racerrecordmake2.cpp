#include "core/hook.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// Next to frontend/racerrecordmake.cpp, which calls it.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0045A5D0, ours (attrib/handle.cpp): thiscall, no stack words.
using StepUp66b900Fn = void NFS_THISCALL(void* handle);

}  // namespace

// 0x0066B900, 16 bytes. When bit 0 of the byte at +0x10 is set, tail-jumps
// to 0x0045A5D0 with the handle in ecx. Cdecl, one word, bare `ret`.
void StepToParentIfOwned_66b900(void* handle) {
    if ((At<unsigned char>(handle, 0x10) & 1u) != 0) {
        ::nfs::CodeAt<StepUp66b900Fn>(0x0045a5d0u)(handle);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0066b900, nfs::frontend::StepToParentIfOwned_66b900);
NFS_DIAGNOSTIC_CODE(0x0066b900, nfs::frontend::StepToParentIfOwned_66b900);
