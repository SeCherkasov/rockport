#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_allocator_tables.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::audio {
namespace {
typedef unsigned AliasWord __attribute__((may_alias));
typedef void* AliasPointer __attribute__((may_alias));
struct __attribute__((may_alias)) AllocationNote {
    volatile unsigned tag;
    volatile unsigned value;
    AllocationNote* volatile next;
};
// Only the first object word and the individually proven callback slots are
// described here; no common full-vtable or allocator-class layout is assumed.
struct __attribute__((may_alias)) AllocatorObject {
    void* volatile table;
};
using ReleaseCallback = int NFS_THISCALL(void* allocator, void* block, int flag);
using AllocateCallback = void* NFS_THISCALL(void* allocator, unsigned bytes,
                                            AllocationNote* note);
typedef ReleaseCallback* AliasRelease __attribute__((may_alias));
typedef AllocateCallback* AliasAllocate __attribute__((may_alias));
static_assert(sizeof(void*) == 4 && sizeof(unsigned) == 4);
static_assert(sizeof(AllocatorObject) == 4 && offsetof(AllocatorObject, table) == 0);
static_assert(sizeof(AllocationNote) == 12);
static_assert(offsetof(AllocationNote, tag) == 0);
static_assert(offsetof(AllocationNote, value) == 4);
static_assert(offsetof(AllocationNote, next) == 8);

void* PrimaryAllocator() {
    return *reinterpret_cast<volatile AliasPointer*>(NFS_AT(bss_009C29D4));
}
void* SecondaryAllocator() {
    return *reinterpret_cast<volatile AliasPointer*>(NFS_AT(bss_009C29D8));
}
void* CallbackTable(void* allocator) {
    return static_cast<AllocatorObject*>(allocator)->table;
}
int ReleaseThrough(volatile AliasWord* input, void* allocator, unsigned offset) {
    void* table = CallbackTable(allocator);
    asm volatile("" : "+r"(table) : : "memory");
    // The original block word is fetched after holding the allocator table.
    void* const block = reinterpret_cast<void*>(input[0]);
    auto* const slot = reinterpret_cast<volatile AliasRelease*>(
        reinterpret_cast<unsigned char*>(table) + offset);
    ReleaseCallback* const release = *slot;
    return release(allocator, block, 0);
}
} // namespace

// 83150B/83157D: caller-provided four-byte storage, not an allocation request.
__attribute__((noipa)) void* NFS_THISCALL
MessageBankRuntime::InitializeSecondaryAllocatorWrapper(void* storage) {
    *static_cast<volatile AliasWord*>(storage) = reinterpret_cast<unsigned>(AllocatorTables().secondary);
    return storage;
}
__attribute__((noipa)) void* NFS_THISCALL
MessageBankRuntime::InitializePrimaryAllocatorWrapper(void* storage) {
    *static_cast<volatile AliasWord*>(storage) = reinterpret_cast<unsigned>(AllocatorTables().primary);
    return storage;
}

// The wrapper receiver and the second original stack word are unused.
__attribute__((noipa, force_align_arg_pointer)) int
MessageBankRuntime::ReleaseWithSecondaryAllocatorIncoming(volatile Word* input) {
    return ReleaseThrough(input, SecondaryAllocator(), 8u);
}
__attribute__((noipa, force_align_arg_pointer)) int
MessageBankRuntime::ReleaseWithPrimaryAllocatorIncoming(volatile Word* input) {
    return ReleaseThrough(input, PrimaryAllocator(), 4u);
}

// 8315AC: size is captured before clearing the local note; the allocator is
// held, but its table and slot zero are freshly read after all three stores.
__attribute__((noipa, force_align_arg_pointer)) void*
MessageBankRuntime::AllocateWithPrimaryAllocatorIncoming(volatile Word* input) {
    void* const allocator = PrimaryAllocator();
    unsigned bytes = input[0];
    asm volatile("" : "+r"(bytes) : : "memory");
    AllocationNote note;
    note.tag = 0;
    note.value = 0;
    note.next = nullptr;
    void* const table = CallbackTable(allocator);
    AllocateCallback* const allocate = *static_cast<volatile AliasAllocate*>(table);
    return allocate(allocator, bytes, &note);
}

// Borrow original S+4; the native callbacks return full EAX, not a byte flag.
__attribute__((naked, noipa)) int NFS_THISCALL
MessageBankRuntime::ReleaseWithSecondaryAllocator(void*, void*, int) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\t"
                 "add $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "ret $8"
                 : : "i"(&MessageBankRuntime::ReleaseWithSecondaryAllocatorIncoming) : "memory");
}

__attribute__((naked, noipa)) int NFS_THISCALL
MessageBankRuntime::ReleaseWithPrimaryAllocator(void*, void*, int) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\t"
                 "add $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "ret $8"
                 : : "i"(&MessageBankRuntime::ReleaseWithPrimaryAllocatorIncoming) : "memory");
}

__attribute__((naked, noipa)) void* NFS_STDCALL
MessageBankRuntime::AllocateWithPrimaryAllocator(unsigned, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\t"
                 "add $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "ret $20"
                 : : "i"(&MessageBankRuntime::AllocateWithPrimaryAllocatorIncoming) : "memory");
}

} // namespace nfs::audio
NFS_BIND_CODE(0x0083150b, nfs::audio::MessageBankRuntime::InitializeSecondaryAllocatorWrapper);
NFS_DIAGNOSTIC_CODE(0x0083150b, nfs::audio::MessageBankRuntime::InitializeSecondaryAllocatorWrapper);
NFS_BIND_CODE(0x0083157d, nfs::audio::MessageBankRuntime::InitializePrimaryAllocatorWrapper);
NFS_DIAGNOSTIC_CODE(0x0083157d, nfs::audio::MessageBankRuntime::InitializePrimaryAllocatorWrapper);
NFS_BIND_CODE(0x00831549, nfs::audio::MessageBankRuntime::ReleaseWithSecondaryAllocator);
NFS_DIAGNOSTIC_CODE(0x00831549, nfs::audio::MessageBankRuntime::ReleaseWithSecondaryAllocator);
NFS_BIND_CODE(0x008315d2, nfs::audio::MessageBankRuntime::ReleaseWithPrimaryAllocator);
NFS_DIAGNOSTIC_CODE(0x008315d2, nfs::audio::MessageBankRuntime::ReleaseWithPrimaryAllocator);
NFS_BIND_CODE(0x008315ac, nfs::audio::MessageBankRuntime::AllocateWithPrimaryAllocator);
NFS_DIAGNOSTIC_CODE(0x008315ac, nfs::audio::MessageBankRuntime::AllocateWithPrimaryAllocator);
