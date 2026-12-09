#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// IsKind, zEcstasy.obj.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004FCC40, 34 bytes of code before its tables. Answers 1 when the kind
// at +0x4 is 2, 5, 7 or 9 and 0 for every other kind: the byte table at
// 0x004FCC6C picks one of two targets of the table at 0x004FCC64 for kinds
// 1..9 (`ja` past it for the rest, unsigned). Only eax and ecx are
// written, as in the original. Thiscall, bare `ret`.
int NFS_THISCALL IsKind_4fcc40(void* self) {
    const unsigned kind = At<unsigned>(self, 0x4u);
    if (kind > 9u) {
        // Opaque: without it GCC selects with cmov from a zeroed edx.
        return ::nfs::Opaque(0);
    }
    return static_cast<int>((0x2a4u >> kind) & 1u);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fcc40, nfs::render::IsKind_4fcc40);
NFS_DIAGNOSTIC_CODE(0x004fcc40, nfs::render::IsKind_4fcc40);
