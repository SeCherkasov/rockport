#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_allocator_tables.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::audio {
namespace {
typedef void* AliasPointer __attribute__((may_alias));
typedef unsigned char AliasByte __attribute__((may_alias));
typedef unsigned AliasWord __attribute__((may_alias));
struct __attribute__((may_alias)) AllocationNote {
    volatile unsigned tag;
    volatile unsigned value;
    AllocationNote* volatile next;
};
using PrimaryAllocate = void* NFS_THISCALL(void* allocator, unsigned bytes,
                                           AllocationNote* note);
struct __attribute__((may_alias)) AllocatorView {
    PrimaryAllocate* volatile* volatile slots;
};
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);
static_assert(sizeof(AllocationNote) == 12);
static_assert(offsetof(AllocationNote, tag) == 0);
static_assert(offsetof(AllocationNote, value) == 4);
static_assert(offsetof(AllocationNote, next) == 8);
static_assert(sizeof(AllocatorView) == 4 && offsetof(AllocatorView, slots) == 0);
volatile AliasByte& RegistryClosed() {
    return *reinterpret_cast<volatile AliasByte*>(NFS_AT(bss_009C29DE));
}
volatile AliasPointer& PrimaryRegistry() {
    return *reinterpret_cast<volatile AliasPointer*>(NFS_AT(bss_009C29D4));
}
volatile AliasPointer& SecondaryRegistry() {
    return *reinterpret_cast<volatile AliasPointer*>(NFS_AT(bss_009C29D8));
}
volatile AliasByte& RegistryChanged() {
    return *reinterpret_cast<volatile AliasByte*>(NFS_AT(bss_009C29D0));
}
} // namespace

// 830F43..830F71: do not read actual S+4 on a refused publication.
__attribute__((noipa, force_align_arg_pointer)) int
MessageBankRuntime::PublishPrimaryIncoming(volatile Word* input) {
    if (RegistryClosed() != 0) return -7;
    if (SecondaryRegistry() != nullptr) SecondaryRegistry() = nullptr;
    void* const allocator = reinterpret_cast<void*>(input[0]);
    PrimaryRegistry() = allocator;
    RegistryChanged() = 1;
    return 0;
}

// Borrow the original argument word while retaining native ECX/EDX.
__attribute__((naked, noipa)) int MessageBankRuntime::PublishPrimary(void*) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2, -8\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1, -12\n\t"
                 "lea 12(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\t"
                 "add $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\t"
                 "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret"
                 : : "i"(&MessageBankRuntime::PublishPrimaryIncoming));
}

// 83193C..83196B: hold the receiver/table before clearing the three-word
// note, then fetch slot zero after those stores. No new failure or EH policy.
__attribute__((noipa)) void* MessageBankRuntime::CreatePrimary(void* allocator) {
    auto* slots = static_cast<AllocatorView*>(allocator)->slots;
    asm volatile("" : "+r"(slots) : : "memory");
    AllocationNote note;
    note.tag = 0;
    note.value = 0;
    note.next = nullptr;
    PrimaryAllocate* const allocate = slots[0];
    void* const block = allocate(allocator, 4u, &note);
    if (block == nullptr) return nullptr;
    *static_cast<volatile AliasWord*>(block) = reinterpret_cast<unsigned>(AllocatorTables().primary);
    return block;
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00830f43, nfs::audio::MessageBankRuntime::PublishPrimary);
NFS_DIAGNOSTIC_CODE(0x00830f43, nfs::audio::MessageBankRuntime::PublishPrimary);
NFS_BIND_CODE(0x0083193c, nfs::audio::MessageBankRuntime::CreatePrimary);
NFS_DIAGNOSTIC_CODE(0x0083193c, nfs::audio::MessageBankRuntime::CreatePrimary);
