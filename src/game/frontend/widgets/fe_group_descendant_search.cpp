#include "core/hook.h"
#include "game/string/string.h"
#include "game/frontend/widgets/fe_group.h"

namespace nfs::frontend {
// Recursion returns the accepted full EAX and its final receiver ECX. Native
// keeps that ECX even when a subsequent sibling provides the eventual match.

unsigned long long FEGroup::FindDescendantWithReplies(
    FEObject* first, const volatile unsigned* keyCell, volatile unsigned* outgoingKey) {
    unsigned receiver = reinterpret_cast<unsigned>(this);
    FEObject* child = first;
    if (child != nullptr) {
        // Native reads original S4 only for a nonempty list, after both saves.
        const unsigned key = *keyCell;
        do {
            auto* const fields = static_cast<volatile FEObject*>(child);
            if (fields->field_10 == key) {
                return (static_cast<unsigned long long>(receiver) << 32) |
                       reinterpret_cast<unsigned>(child);
            }
            if (fields->kind == 5) {
                *outgoingKey = key;
                const unsigned long long found = FindDescendantReply(
                    reinterpret_cast<FEGroup*>(child), key);
                receiver = static_cast<unsigned>(found >> 32);
                if (static_cast<unsigned>(found) != 0) return found;
            }
            child = reinterpret_cast<FEObject*>(fields->field_4);
        } while (child != nullptr);
    }
    return static_cast<unsigned long long>(receiver) << 32;
}

FEObject* FEGroup::FindDescendant(unsigned key) {
    FEObject* const first = static_cast<volatile FEGroup*>(this)->children.head;
    volatile unsigned outgoingKey;
    return reinterpret_cast<FEObject*>(static_cast<unsigned>(
        FindDescendantWithReplies(first, &key, &outgoingKey)));
}

FEObject* FEGroup::FindDescendantNamed(const char* name) {
    return FindDescendant(str::HashUpperUnsigned(name));
}

unsigned long long __attribute__((noipa, force_align_arg_pointer))
FEGroup::FindDescendantBody(FEGroup* self, FEObject* first,
                        const volatile unsigned* key, volatile unsigned* outgoingKey) {
    return self->FindDescendantWithReplies(first, key, outgoingKey);
}

// Native named homes remain concrete cells in each entry. Additional helper
// frames and numerical parent/child ESP distances are private, not identical.
unsigned long long __attribute__((naked, noipa))
FEGroup::FindDescendantReply(FEGroup*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp, -8\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "andl $-16, %%esp\n\tsubl $12, %%esp\n\t"
        "movl 8(%%ebp), %%ecx\n\tpushl 12(%%ebp)\n\t"
        "call %P[find]\n\tmovl %%ecx, %%edx\n\t"
        "leave\n\t.cfi_def_cfa %%esp, 4\n\t.cfi_restore %%ebp\n\tret\n\t"
        :: [find] "i"(&FEGroup::FindDescendantStorage) : "memory");
}
FEObject* NFS_THISCALL __attribute__((naked, noipa))
FEGroup::FindDescendantStorage(FEGroup*, unsigned) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -8\n\t"
        // Load head before writing the native saved EDI home S-8.
        "movl 100(%%ecx), %%esi\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%edi, -12\n\t"
        "subl $4, %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 20(%%esp), %%edx\n\tleal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $16, %%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "movl %%edx, %%ecx\n\tpopl %%edx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%edi\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4\n\t"
        :: [body] "i"(&FEGroup::FindDescendantBody) : "memory");
}

// Keep the original early name, actual S-8 hash argument, key replacement in
// that same outgoing home, and late saved ESI. Hash provider stays accepted.
FEObject* NFS_THISCALL __attribute__((naked, noipa))
FEGroup::FindDescendantNamedStorage(FEGroup*, const char*) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -8\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmovl %%ecx, %%esi\n\t"
        "call " NFS_ASM_CODE(5960128) "\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmovl %%esi, %%ecx\n\t"
        "call %P[find]\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4\n\t"
        :: [find] "i"(&FEGroup::FindDescendantStorage) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005ae890, nfs::frontend::FEGroup::FindDescendantStorage);
NFS_DIAGNOSTIC_CODE(0x005ae890, nfs::frontend::FEGroup::FindDescendantStorage);
NFS_BIND_CODE(0x005b54a0, nfs::frontend::FEGroup::FindDescendantNamedStorage);
NFS_DIAGNOSTIC_CODE(0x005b54a0, nfs::frontend::FEGroup::FindDescendantNamedStorage);
