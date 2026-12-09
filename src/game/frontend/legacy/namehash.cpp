#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str



// NameHash, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0059AC10, 73 bytes. Font unload: a record whose first word is not
// 0x00030201 answers 0. Otherwise the font named at +0x8 (FEHashUpper,
// 0x005AF1C0, cdecl; FindFont, 0x00585B50, cdecl) is, when loaded,
// unlinked from its ring (next +0x0, prev +0x4), torn down (0x00585D00,
// thiscall, bare `ret`) and freed (0x00652B00, cdecl); answers 1 either
// way. cdecl, bare `ret`.
using Hash59ac10Fn = unsigned(const char* name);

// 0x00572000, 68 bytes. The name hash of a resource: a 0x00030203 record
// (+0x18) answers the upper-case hash (FEHashUpper, 0x005AF1C0, cdecl) of
// the name at +0x28 of the header at +0x14, provided the header carries
// the tags 0xE76E4546 (+0x0) and 0x64486B50 (+0x8) and a version (+0x10)
// of at least 0x20000 (unsigned); a 0x00030210 record answers its word at
// +0x8; anything else 0. Thiscall, bare `ret`.
unsigned NFS_THISCALL NameHash_572000(void* self) {
    void* const record = At<void*>(self, 0x18);
    const unsigned kind = At<unsigned>(record, 0x0);
    if (kind == 0x00030203u) {
        void* const header = At<void*>(self, 0x14);
        if (At<unsigned>(header, 0x0) != 0xe76e4546u ||
            At<unsigned>(header, 0x8) != 0x64486b50u ||
            At<unsigned>(header, 0x10) < 0x20000u) {
            return 0u;
        }
        return ::nfs::Named<Hash59ac10Fn>(&::nfs::str::HashUpperUnsigned)(
            static_cast<const char*>(header) + 0x28);
    }
    if (kind == 0x00030210u) {
        return At<unsigned>(record, 0x8);
    }
    return 0u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00572000, nfs::frontend::NameHash_572000);
NFS_DIAGNOSTIC_CODE(0x00572000, nfs::frontend::NameHash_572000);
