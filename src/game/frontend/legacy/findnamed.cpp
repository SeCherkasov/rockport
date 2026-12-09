#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str



// FindNamed, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005B21B0, 91 bytes. Finds a named resource in the list at +0x8 (next
// at +0x4): the upper-case hash of the name (0x005AF1C0, cdecl) must match
// +0x10, the mask 1 << kind must equal +0x20, and bStrICmp (0x00460DD0) of
// +0xC with the name must be zero. thiscall, `ret 0x8`, answers the node
// or null.
using HashUpper5b21b0Fn = unsigned(const char* text);
using Compare5b21b0Fn = int(const char* left, const char* right);

void* NFS_THISCALL FindNamed_5b21b0(void* self, const char* name,
                                    unsigned kind) {
    const unsigned mask = 1u << (kind & 0x1fu);
    const unsigned hash =
        ::nfs::Named<HashUpper5b21b0Fn>(&::nfs::str::HashUpperUnsigned)(name);
    for (void* node = At<void*>(self, 0x8); node != nullptr;
         node = At<void*>(node, 0x4)) {
        if (At<unsigned>(node, 0x10) == hash &&
            At<unsigned>(node, 0x20) == mask &&
            ::nfs::Named<Compare5b21b0Fn>(&::nfs::str::CompareNoCase)(
                At<const char*>(node, 0xc), name) == 0) {
            return node;
        }
    }
    return nullptr;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b21b0, nfs::frontend::FindNamed_5b21b0);
NFS_DIAGNOSTIC_CODE(0x005b21b0, nfs::frontend::FindNamed_5b21b0);
