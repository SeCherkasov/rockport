#include "game/memory/pools/fast_memory.h"
#include "game/camera/controllers/camera_registry_storage.h"
#include "game/containers/link_membership_registry.h"

#include "core/hook.h"
#include "game/containers/linked_list.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/shared/objects.h"

namespace nfs::containers {
namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& Cell(unsigned address) { return *reinterpret_cast<volatile Word*>(address); }
unsigned Address(const volatile void* value) { return reinterpret_cast<unsigned>(value); }
}

__attribute__((noipa, force_align_arg_pointer))
unsigned LinkMembershipRegistry::PrepareInsert(
    Pending* pending, volatile unsigned* value, unsigned savedEsi,
    unsigned savedEdi, unsigned savedEbx) {
    const unsigned list = Cell(::nfs::camera::CameraMembershipListAddress());
    const unsigned head = Cell(list + 4u);
    unsigned node = Cell(head);
    // Native pushes ESI/EDI only after capturing the initial empty comparison.
    Cell(Address(value) - 8u) = savedEsi;
    Cell(Address(value) - 12u) = savedEdi;
    if (node != head) {
        const unsigned wanted = Cell(Address(value));
        while (Cell(node + 8u) != wanted) {
            node = Cell(node);
            if (node == head) break;
        }
    }
    const unsigned sentinel = Cell(list + 4u);
    pending->list = list;
    pending->action = 0u;
    if (node != sentinel) return node;

    const unsigned last = Cell(sentinel + 4u);
    Cell(Address(value) - 16u) = savedEbx;
    // Actual native outgoing cells: value address, previous, next, in PUSH order.
    Cell(Address(value) - 20u) = Address(value);
    Cell(Address(value) - 24u) = last;
    Cell(Address(value) - 28u) = sentinel;
    pending->action = 1u;
    return sentinel;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned LinkMembershipRegistry::PublishInsertion(unsigned sentinel, unsigned fresh) {
    // Incsize has already returned. It may have changed the fresh previous link.
    Cell(sentinel + 4u) = fresh;
    const unsigned previous = Cell(fresh + 4u);
    Cell(previous) = fresh;
    return previous;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned LinkMembershipRegistry::PrepareRemoval(Pending* pending, volatile unsigned* value) {
    const unsigned list = Cell(::nfs::camera::CameraMembershipListAddress());
    const unsigned head = Cell(list + 4u);
    unsigned node = Cell(head);
    if (node != head) {
        const unsigned wanted = Cell(Address(value));
        while (Cell(node + 8u) != wanted) {
            node = Cell(node);
            if (node == head) break;
        }
    }
    const unsigned sentinel = Cell(list + 4u);
    pending->list = list;
    pending->action = 0u;
    if (node == sentinel) return node;
    // Native's second end check uses the same held operands, with no reread.
    const unsigned previous = Cell(node + 4u);
    const unsigned next = Cell(node);
    Cell(previous) = next;
    const unsigned freshNext = Cell(node);
    const unsigned freshPrevious = Cell(node + 4u);
    // These PUSH stores precede the second unlink store in the native body.
    Cell(Address(value) - 12u) = 0u;
    Cell(Address(value) - 16u) = 12u;
    Cell(freshNext + 4u) = freshPrevious;
    Cell(Address(value) - 20u) = node;
    pending->action = 1u;
    return node;
}

// Raw orchestration retains actual S+4, late saved-register slots, and the
// allocator's original three-word packet. C++ owns search and publication.
__attribute__((naked, noipa))
unsigned LinkMembershipRegistry::Insert(void*) {
    asm volatile(
        "sub $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
        "lea 16(%%esp),%%eax\n\tsub $32,%%esp\n\t.cfi_adjust_cfa_offset 32\n\t"
        "lea 8(%%esp),%%edx\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[prepare]\n\t"
        "mov 32(%%esp),%%edx\n\tcmpl $0,28(%%esp)\n\t"
        "lea 52(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -52\n\t"
        ".cfi_offset 6,-8\n\t.cfi_offset 7,-12\n\tje 1f\n\t"
        ".cfi_remember_state\n\t.cfi_offset 3,-16\n\t"
        "mov %%eax,%%esi\n\tmov %%edx,%%ebx\n\tlea 16(%%esp),%%eax\n\t"
        "sub $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
        "call %P[allocate]\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "push $1\n\t.cfi_adjust_cfa_offset 4\n\tmov %%ebx,%%ecx\n\tmov %%eax,%%edi\n\t"
        "call %P[grow]\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "sub $32,%%esp\n\t.cfi_adjust_cfa_offset 32\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[publish]\n\t"
        "add $40,%%esp\n\t.cfi_adjust_cfa_offset -40\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tjmp 2f\n\t"
        "1: .cfi_restore_state\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "2: pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: [prepare] "i"(&PrepareInsert), [publish] "i"(&PublishInsertion)
           , [allocate] "i"(&NodeList::AllocateValueNodeFromCaller)
           , [grow] "i"(&NodeList::GrowMembershipSize)
        : "memory");
}

// The free is made on the prepared original packet after the C++ stage has
// unwound. Its physical EAX survives the late size decrement unchanged.
__attribute__((naked, noipa))
unsigned LinkMembershipRegistry::RemoveFirst(void*) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "lea 8(%%esp),%%eax\n\tsub $32,%%esp\n\t.cfi_adjust_cfa_offset 32\n\t"
        "lea 8(%%esp),%%edx\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[prepare]\n\t"
        "mov 20(%%esp),%%edx\n\tcmpl $0,16(%%esp)\n\t"
        "lea 40(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -40\n\tje 1f\n\t"
        "mov %%edx,%%esi\n\tsub $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
        "mov $%c[pool],%%ecx\n\tcall %P[release]\n\t"
        ".cfi_adjust_cfa_offset -12\n\tdecl 8(%%esi)\n\t"
        "1: pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: [prepare] "i"(&PrepareRemoval), [pool] "i"(NFS_AT(fastMemoryPool)),
           [release] "i"(&::nfs::memory::FastMemFree) : "memory");
}
}  // namespace nfs::containers

NFS_BIND_CODE(0x00486130, nfs::containers::LinkMembershipRegistry::Insert);
NFS_DIAGNOSTIC_CODE(0x00486130, nfs::containers::LinkMembershipRegistry::Insert);
NFS_BIND_CODE(0x00480f90, nfs::containers::LinkMembershipRegistry::RemoveFirst);
NFS_DIAGNOSTIC_CODE(0x00480f90, nfs::containers::LinkMembershipRegistry::RemoveFirst);
