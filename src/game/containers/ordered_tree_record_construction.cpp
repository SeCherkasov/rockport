#include "game/containers/ordered_tree_record_construction.h"

#include "core/hook.h"

namespace nfs::containers {

OrderedTreeRecord* OrderedTreeRecord::ConstructFrom(
    const volatile OrderedTreeRecordConstruction& incoming) {
    auto* const heldParent = incoming.parent;
    links.left = incoming.left;
    links.right = incoming.right;
    const auto* const source = incoming.value;
    links.parent = heldParent;

    value.first = source->first;
    const unsigned second = source->second;
    const unsigned char suppliedColor = incoming.color;
    value.second = second;
    color = suppliedColor;
    isEnd = 0;
    return this;
}

namespace {

__attribute__((force_align_arg_pointer))
OrderedTreeRecord* ConstructRecord(
    OrderedTreeRecord* self,
    const volatile OrderedTreeRecordConstruction* incoming) {
    return self->ConstructFrom(*incoming);
}

// Keep native function identities distinct while sharing typed construction.
template <unsigned Identity>
__attribute__((naked, noipa, no_icf))
OrderedTreeRecord* NFS_THISCALL ConstructRecordEntry(
    [[maybe_unused]] OrderedTreeRecord* self,
    [[maybe_unused]] OrderedTreeLinks* left,
    [[maybe_unused]] OrderedTreeLinks* parent,
    [[maybe_unused]] OrderedTreeLinks* right,
    [[maybe_unused]] const volatile OrderedTreeRecordValue* value,
    [[maybe_unused]] unsigned char color) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[construct]\n\t"
        "addl $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret $20\n\t"
        :
        : [construct] "i" (&ConstructRecord)
        : "eax", "ecx", "edx", "memory");
}

} // namespace

} // namespace nfs::containers

NFS_BIND_CODE(0x00500740, nfs::containers::ConstructRecordEntry<0x00500740>);
NFS_DIAGNOSTIC_CODE(0x00500740, nfs::containers::ConstructRecordEntry<0x00500740>);
NFS_BIND_CODE(0x00500780, nfs::containers::ConstructRecordEntry<0x00500780>);
NFS_DIAGNOSTIC_CODE(0x00500780, nfs::containers::ConstructRecordEntry<0x00500780>);
NFS_BIND_CODE(0x00578330, nfs::containers::ConstructRecordEntry<0x00578330>);
NFS_DIAGNOSTIC_CODE(0x00578330, nfs::containers::ConstructRecordEntry<0x00578330>);
NFS_BIND_CODE(0x00578370, nfs::containers::ConstructRecordEntry<0x00578370>);
NFS_DIAGNOSTIC_CODE(0x00578370, nfs::containers::ConstructRecordEntry<0x00578370>);
NFS_BIND_CODE(0x005e0430, nfs::containers::ConstructRecordEntry<0x005e0430>);
NFS_DIAGNOSTIC_CODE(0x005e0430, nfs::containers::ConstructRecordEntry<0x005e0430>);
NFS_BIND_CODE(0x005e0470, nfs::containers::ConstructRecordEntry<0x005e0470>);
NFS_DIAGNOSTIC_CODE(0x005e0470, nfs::containers::ConstructRecordEntry<0x005e0470>);
NFS_BIND_CODE(0x006098d0, nfs::containers::ConstructRecordEntry<0x006098d0>);
NFS_DIAGNOSTIC_CODE(0x006098d0, nfs::containers::ConstructRecordEntry<0x006098d0>);
NFS_BIND_CODE(0x006355e0, nfs::containers::ConstructRecordEntry<0x006355e0>);
NFS_DIAGNOSTIC_CODE(0x006355e0, nfs::containers::ConstructRecordEntry<0x006355e0>);
NFS_BIND_CODE(0x00655b20, nfs::containers::ConstructRecordEntry<0x00655b20>);
NFS_DIAGNOSTIC_CODE(0x00655b20, nfs::containers::ConstructRecordEntry<0x00655b20>);
NFS_BIND_CODE(0x0066eac0, nfs::containers::ConstructRecordEntry<0x0066eac0>);
NFS_DIAGNOSTIC_CODE(0x0066eac0, nfs::containers::ConstructRecordEntry<0x0066eac0>);
NFS_BIND_CODE(0x0066eb00, nfs::containers::ConstructRecordEntry<0x0066eb00>);
NFS_DIAGNOSTIC_CODE(0x0066eb00, nfs::containers::ConstructRecordEntry<0x0066eb00>);
NFS_BIND_CODE(0x00675dd0, nfs::containers::ConstructRecordEntry<0x00675dd0>);
NFS_DIAGNOSTIC_CODE(0x00675dd0, nfs::containers::ConstructRecordEntry<0x00675dd0>);
NFS_BIND_CODE(0x006a6400, nfs::containers::ConstructRecordEntry<0x006a6400>);
NFS_DIAGNOSTIC_CODE(0x006a6400, nfs::containers::ConstructRecordEntry<0x006a6400>);
NFS_BIND_CODE(0x006eff50, nfs::containers::ConstructRecordEntry<0x006eff50>);
NFS_DIAGNOSTIC_CODE(0x006eff50, nfs::containers::ConstructRecordEntry<0x006eff50>);
NFS_BIND_CODE(0x00726500, nfs::containers::ConstructRecordEntry<0x00726500>);
NFS_DIAGNOSTIC_CODE(0x00726500, nfs::containers::ConstructRecordEntry<0x00726500>);
NFS_BIND_CODE(0x0073fd30, nfs::containers::ConstructRecordEntry<0x0073fd30>);
NFS_DIAGNOSTIC_CODE(0x0073fd30, nfs::containers::ConstructRecordEntry<0x0073fd30>);
NFS_BIND_CODE(0x0076b310, nfs::containers::ConstructRecordEntry<0x0076b310>);
NFS_DIAGNOSTIC_CODE(0x0076b310, nfs::containers::ConstructRecordEntry<0x0076b310>);
NFS_BIND_CODE(0x0076b940, nfs::containers::ConstructRecordEntry<0x0076b940>);
NFS_DIAGNOSTIC_CODE(0x0076b940, nfs::containers::ConstructRecordEntry<0x0076b940>);
NFS_BIND_CODE(0x0076b9a0, nfs::containers::ConstructRecordEntry<0x0076b9a0>);
NFS_DIAGNOSTIC_CODE(0x0076b9a0, nfs::containers::ConstructRecordEntry<0x0076b9a0>);
NFS_BIND_CODE(0x0076b9e0, nfs::containers::ConstructRecordEntry<0x0076b9e0>);
NFS_DIAGNOSTIC_CODE(0x0076b9e0, nfs::containers::ConstructRecordEntry<0x0076b9e0>);
NFS_BIND_CODE(0x0078f750, nfs::containers::ConstructRecordEntry<0x0078f750>);
NFS_DIAGNOSTIC_CODE(0x0078f750, nfs::containers::ConstructRecordEntry<0x0078f750>);
