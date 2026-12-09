#include "game/attrib/database/attribute_entries.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



// HashName, zGameplay.obj.

namespace nfs::race {
namespace {
// 0x00460BF0, bStringHash: cdecl.
using HashFn5dbf60 = unsigned(const char* text);

}  // namespace

// 0x00454810, Attrib::Instance::GetAttributePointer: thiscall, `ret 0x8`.
// 0x006269B0, Attrib::DefaultDataArea: cdecl (size).
using Default5dd010Fn = void*(unsigned size);

// 0x005DD010, 53 bytes. Hashes the string attribute 0xE244F26B[index] of
// the instance in ecx (default data area of 4 bytes on a miss), skipping a
// leading '*'. The instance is not touched here; ecx goes on to
// GetAttributePointer. Thiscall, `ret 0x4`.
unsigned NFS_THISCALL HashName_5dd010(void* self, unsigned index) {
    void* slot = ::nfs::attrib::GetValuePtr(
        self, 0xe244f26bu, static_cast<int>(index));
    if (slot == nullptr) {
        slot = ::nfs::Named<Default5dd010Fn>(&::nfs::attrib::DefaultValuePtr)(4u);
    }
    const char* text = *static_cast<const char**>(slot);
    if (text != nullptr && *text == '*') {
        ++text;
    }
    return ::nfs::Named<HashFn5dbf60>(&::nfs::str::Hash)(text);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005dd010, nfs::race::HashName_5dd010);
NFS_DIAGNOSTIC_CODE(0x005dd010, nfs::race::HashName_5dd010);
