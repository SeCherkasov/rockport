#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



// CarPart attribute readers of zWorld, next to car/carpart.cpp.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00747AA0, 29 bytes. The float at +0x04 of the part's attribute
// `key`, or the float fallback when the part has none. The attribute comes
// from CarPart::GetAttribute 0x00739730 (thiscall over two words, `ret
// 0x8`, asked with 0; it opens on `mov ax,[ecx+0xa]`, so the part passes
// through ecx untouched). Both paths end `fld DWORD; ret 0x8`. thiscall,
// two stack words, `ret 8`.
using Attribute747aaFn = void* NFS_THISCALL(void* part, unsigned key,
                                            unsigned index);

float NFS_THISCALL AttributeFloat_747aa0(void* part, unsigned key,
                                         float fallback) {
    void* const attribute =
        ::nfs::CodeAt<Attribute747aaFn>(0x00739730u)(part, key, 0);
    if (attribute == nullptr) {
        return fallback;
    }
    return At<float>(attribute, 0x4);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00747aa0, nfs::car::AttributeFloat_747aa0);
NFS_DIAGNOSTIC_CODE(0x00747aa0, nfs::car::AttributeFloat_747aa0);
