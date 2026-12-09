#include "game/lua/bindings/registry_lifecycle.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/stl/legacy/nodetraits.h"
#include "core/hook.h"

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) AttributeInvocation {
    unsigned char unk_00[8];
    attrib::EntryCursor* volatile cursor;
};
static_assert(offsetof(AttributeInvocation, cursor) == 8);
using AttributeHandler = void(AttributeInvocation*);
}
void BindingRegistry::Dispatch(volatile unsigned* holderCell) {
    auto* const holder = reinterpret_cast<AttributeInvocation*>(*holderCell);
    const unsigned key = holder->cursor->TypeKey();
    // Native uses the original holder argument word as the lookup key cell.
    *holderCell = key;
    using Node = stl::NodeOf<stl::Node1c>;
    auto* const tree = reinterpret_cast<stl::TreeOf<stl::Node1c>*>(&procedures);
    Node* found;
    stl::Find<stl::Node1c>(tree, &found, const_cast<const unsigned*>(holderCell));
    if (static_cast<void*>(found) ==
        static_cast<volatile BindingRegistry*>(this)->procedures.head) return;
    auto* const handlerCell = reinterpret_cast<AttributeHandler* const volatile*>(
        reinterpret_cast<unsigned>(found) + 0x14u);
    AttributeHandler* const handler = *handlerCell;
    if (handler != nullptr) handler(holder);
}
namespace {
void DispatchIncoming(BindingRegistry* registry, volatile unsigned* holderCell) {
    registry->Dispatch(holderCell);
}
}
void NFS_THISCALL __attribute__((naked, noipa)) Dispatch_612fd0(void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&DispatchIncoming) : "memory");
}
}  // namespace nfs::lua
NFS_BIND_CODE(0x00612fd0, nfs::lua::Dispatch_612fd0);
NFS_DIAGNOSTIC_CODE(0x00612fd0, nfs::lua::Dispatch_612fd0);
