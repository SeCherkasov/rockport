#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// ResetRows, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using Plain513aa0Fn = void NFS_THISCALL(void* self);
using Item513aa0Fn = void* NFS_THISCALL(void* self, int number);

}  // namespace

// 0x00513AA0, 86 bytes. Resets two option rows: the words at 0x0091CBEC
// and 0x0091CBF0 are cleared before rows 3 and 4 respectively, and each
// row (0x00588280, thiscall, `ret 0x4`, asked afresh every time) gets its
// slot 0xC and then its slot 0x20, both thiscall; the last is a tail jump.
// thiscall, bare `ret`.
void NFS_THISCALL ResetRows_513aa0(void* self) {
    NFS_OBJ(bss_0091CBE0, .field_0C_bits) = 0u;
    void* row = ::nfs::CodeAt<Item513aa0Fn>(0x00588280u)(self, 3);
    Slot<Plain513aa0Fn>(row, 0xc)(row);
    row = ::nfs::CodeAt<Item513aa0Fn>(0x00588280u)(self, 3);
    Slot<Plain513aa0Fn>(row, 0x20)(row);
    NFS_OBJ(bss_0091CBE0, .field_10_bits) = 0u;
    row = ::nfs::CodeAt<Item513aa0Fn>(0x00588280u)(self, 4);
    Slot<Plain513aa0Fn>(row, 0xc)(row);
    row = ::nfs::CodeAt<Item513aa0Fn>(0x00588280u)(self, 4);
    Slot<Plain513aa0Fn>(row, 0x20)(row);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00513aa0, nfs::frontend::ResetRows_513aa0);
NFS_DIAGNOSTIC_CODE(0x00513aa0, nfs::frontend::ResetRows_513aa0);
