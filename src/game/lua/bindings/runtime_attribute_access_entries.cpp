#include "game/lua/bindings/runtime_attribute_access.h"
#include "core/hook.h"

namespace nfs::lua {
// The original state formal doubles as the later hash/type-key argument cell.
#define ATTRIBUTE_FRONT(name, implementation) \
__attribute__((naked, noipa)) int RuntimeAttributeAccess::name(ValueStack*) { \
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
        "call %c[target]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" \
        : : [target] "i"(&implementation) : "memory"); \
}
ATTRIBUTE_FRONT(Read, ReadIncoming)
ATTRIBUTE_FRONT(Write, WriteIncoming)
#undef ATTRIBUTE_FRONT
} // namespace nfs::lua
NFS_BIND_CODE(0x0061bb60, nfs::lua::RuntimeAttributeAccess::Read);
NFS_DIAGNOSTIC_CODE(0x0061bb60, nfs::lua::RuntimeAttributeAccess::Read);
NFS_BIND_CODE(0x0061bd60, nfs::lua::RuntimeAttributeAccess::Write);
NFS_DIAGNOSTIC_CODE(0x0061bd60, nfs::lua::RuntimeAttributeAccess::Write);
