#include "game/sim/listener_storage.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::sim {
namespace {
struct __attribute__((may_alias)) ContainsArguments {
    unsigned listener;
    unsigned source;
};
struct __attribute__((may_alias)) RecordOwnerView {
    unsigned char unknown00[0x14];
    ListenerRecord* first;
    ListenerRecord* last;
};
static_assert(sizeof(ContainsArguments) == 8);
static_assert(offsetof(RecordOwnerView, first) == 0x14);
static_assert(offsetof(RecordOwnerView, last) == 0x18);

__attribute__((force_align_arg_pointer, noipa))
unsigned ContainsRecord(void* object, ContainsArguments& arguments) {
    const auto& cells = static_cast<const volatile ContainsArguments&>(arguments);
    const unsigned listener = cells.listener;
    const unsigned source = cells.source;
    const auto* const owner = static_cast<const volatile RecordOwnerView*>(object);
    ListenerRecord* const last = owner->last;
    ListenerRecord* const first = owner->first;
    // 6F10E0 lends its original second incoming word to the find result.
    const ListenerFindArguments search{reinterpret_cast<void**>(&arguments.source),
                                        first, last, source, listener};
    ListenerRecordRange::FindArguments(search);
    return cells.source != reinterpret_cast<unsigned>(last) ? 1u : 0u;
}
}  // namespace

// Both native find copies borrow all five cdecl words. The domain helper
// reads keys only for a nonempty range and reloads result after the search.
__attribute__((naked)) void* FindListenerRecord(
    void**, ListenerRecord*, ListenerRecord*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&ListenerRecordRange::FindArguments));
}
__attribute__((naked)) void* RemoveListenerRecords(
    void**, ListenerRecord*, ListenerRecord*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&ListenerRecordRange::RemoveArguments));
}
__attribute__((naked)) unsigned NFS_THISCALL ContainsListenerRecord(
    void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&ContainsRecord));
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006f04d0, nfs::sim::FindListenerRecord);
NFS_DIAGNOSTIC_CODE(0x006f04d0, nfs::sim::FindListenerRecord);
NFS_BIND_CODE(0x006f0080, nfs::sim::FindListenerRecord);
NFS_DIAGNOSTIC_CODE(0x006f0080, nfs::sim::FindListenerRecord);
NFS_BIND_CODE(0x006f3cd0, nfs::sim::RemoveListenerRecords);
NFS_DIAGNOSTIC_CODE(0x006f3cd0, nfs::sim::RemoveListenerRecords);
NFS_BIND_CODE(0x006f10e0, nfs::sim::ContainsListenerRecord);
NFS_DIAGNOSTIC_CODE(0x006f10e0, nfs::sim::ContainsListenerRecord);
