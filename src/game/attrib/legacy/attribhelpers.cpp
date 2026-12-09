#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/legacy/class_00893c3c.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/database/database.h"
#include "game/memory/allocation/attribute_allocator.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



// Bodies of zAttribSys.obj that have no file of their own yet.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004545C0, 33 bytes. Deleting destructor (vtable 0x00893C2C slot 4):
// stores the vtable 0x00893C3C and, with bit 0 of the flags, frees self
// with its 8 bytes through 0x004545F0 (cdecl, two words). Answers self.
// thiscall, ret 0x4.
void* NFS_THISCALL Delete_4545c0(void* self, unsigned flags) {
    static_cast<Class_00893C3C*>(self)->field_0 = NFS_AT(rdata_00893C2C, 0x10);
    if ((flags & 1u) != 0) {
        ::nfs::memory::AttributeAllocation::FreeAccounted(self, 0x8u);
    }
    return self;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004545c0, nfs::attrib::Delete_4545c0);
NFS_DIAGNOSTIC_CODE(0x004545c0, nfs::attrib::Delete_4545c0);
