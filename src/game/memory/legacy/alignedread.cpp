#include "core/hook.h"
#include "platform/imports.h"
#include "core/original.h"

// A pointer check on the zBWare side of the heap: alignment first, then a
// one-byte IsBadReadPtr.

namespace nfs::memory {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0045CD30, 33 bytes. 1 when `pointer` is a multiple of `alignment` (a
// power of two: the test is pointer & (alignment - 1)) and IsBadReadPtr
// (import 0x0089018C) accepts one byte at it; 0 otherwise, including the
// misaligned case, which never reaches the import. Callers at 0x00463570,
// 0x004636CA and 0x00523C15 read eax. Cdecl, bare `ret`.
using IsBadRead45cd30Fn = int NFS_STDCALL(const void* at, unsigned bytes);

unsigned IsReadableAligned_45cd30(const void* pointer, unsigned alignment) {
    if ((reinterpret_cast<unsigned>(pointer) & (alignment - 1u)) != 0u) {
        return 0u;
    }
    return Global<IsBadRead45cd30Fn*>(NFS_IMPORT_AT(IsBadReadPtr))(pointer, 1u) == 0 ? 1u
                                                                     : 0u;
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x0045cd30, nfs::memory::IsReadableAligned_45cd30);
NFS_DIAGNOSTIC_CODE(0x0045cd30, nfs::memory::IsReadableAligned_45cd30);
