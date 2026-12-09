#include "core/hook.h"

// Two unreferenced readers of a bound handle next to the engine leaves
// of attrib/enginefloats.cpp: that file binds the engine collection and
// reads the red line at +0x58 of the record the handle stands on; these
// read +0x58 and +0x5C of the record at +0x08 of a handle; which
// collection the handle is bound to is not visible here.

namespace nfs::attrib {
namespace {

template <class T>
T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<T*>(
        const_cast<unsigned char*>(static_cast<const unsigned char*>(base)) +
        offset);
}

}  // namespace

// 0x0066C550, 11 bytes. The float at +0x58 of the handle's record (a plain
// `fld`). Cdecl, `ret`.
float Field58_66c550(const void* handle) {
    return At<float>(At<void*>(handle, 0x8), 0x58);
}

// 0x0066C5B0, 11 bytes. The float at +0x5C of the handle's record. Cdecl,
// `ret`.
float Field5c_66c5b0(const void* handle) {
    return At<float>(At<void*>(handle, 0x8), 0x5c);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0066c550, nfs::attrib::Field58_66c550);
NFS_DIAGNOSTIC_CODE(0x0066c550, nfs::attrib::Field58_66c550);
NFS_BIND_CODE(0x0066c5b0, nfs::attrib::Field5c_66c5b0);
NFS_DIAGNOSTIC_CODE(0x0066c5b0, nfs::attrib::Field5c_66c5b0);
