#include "game/attrib/database/attribute_entries.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// IsStarred, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00454810, Attrib::Instance::GetAttributePointer: thiscall, `ret 0x8`.
// 0x006269B0, Attrib::DefaultDataArea: cdecl, one word.
using DefaultAreaFn = void*(unsigned size);

// 0x005DD050, 55 bytes. Reads the string attribute 0xE244F26B at `index`
// (the default data area of 4 bytes when absent) and answers whether it
// starts with '*'; false when the string pointer is null. Thiscall (this
// passes straight to the attribute lookup), `ret 0x4`.
bool NFS_THISCALL IsStarred_5dd050(void* self, unsigned index) {
    void* cell =
        ::nfs::attrib::GetValuePtr(self, 0xe244f26bu, static_cast<int>(index));
    if (cell == nullptr) {
        cell = ::nfs::Named<DefaultAreaFn>(&::nfs::attrib::DefaultValuePtr)(4u);
    }
    const char* const text = At<const char*>(cell, 0x0u);
    if (text == nullptr) {
        return false;
    }
    return *text == '*';
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005dd050, nfs::race::IsStarred_5dd050);
NFS_DIAGNOSTIC_CODE(0x005dd050, nfs::race::IsStarred_5dd050);
